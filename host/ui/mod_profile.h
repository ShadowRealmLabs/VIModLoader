// Portable per-install controls. No path supplied by the UI reaches the filesystem.
#pragma once
#include <stdint.h>
#include <stddef.h>
#include <string.h>
#include "keymap.h"
namespace vp { namespace permod {
constexpr unsigned padBase=256, width=padBase+14, automatic=15, idLen=16;
constexpr unsigned record=idLen+width+1, maxProfiles=256;
constexpr char path[]="mods/ModKeys.dat", disk[]="mods+modkeys.dat";
constexpr char discovery[]="mods/KeyHints.dat", hintsDisk[]="mods+keyhints.dat";
constexpr unsigned baseKeys[]={112,113,114,115,116,117,118,119,120,121,122,123,45,36};
inline bool valid(unsigned k) {
    if(k>=padBase) return k<width;
    return k>=8 && k<255 && !(k>=16 && k<=18) && !(k>=91 && k<=93)
        && !(k>=160 && k<=165) && !(k>=195 && k<=218) && k!=231;
}
inline void identity(const char* key, bool usb, char* out) {
    uint64_t id=14695981039346656037ULL ^ uint64_t(usb);
    for(;*key;key++) {
        unsigned char c=*key;
        if(c>='A' && c<='Z') c+=32;
        id=(id^c)*1099511628211ULL;
    }
    for(unsigned i=idLen;i;--i,id>>=4) out[i-1]="0123456789abcdef"[id&15];
    out[idLen]=0;
}
inline bool identifier(const char* p) {
    for(unsigned i=0;i<idLen;i++)
        if(!(p[i]>='a' && p[i]<='f') && !(p[i]>='0' && p[i]<='9')) return false;
    return true;
}
// A = explicitly off, B..O = physical partner, P = inherit. Keyboard and
// controller have separate namespaces. Default global mappings stay live.
struct Profile {
    char code[width];
    void reset() { memset(code,'P',width); }
    bool empty() const { for(auto c:code) if(c!='P')return false;return true; }
    static bool check(const char* text, bool hints=false) {
        unsigned used=0;
        for(unsigned k=0;k<width;k++){
            if(k==padBase) used=0;
            unsigned v=unsigned(text[k]-'A');
            if(v==automatic)continue;
            if(!valid(k)||v>14||(hints&&v!=0))return false;
            if(v && (used&(1u<<v)))return false;
            used|=1u<<v;
        }
        return true;
    }
    unsigned direct(unsigned k) const {return unsigned(code[k]-'A');}
    unsigned slot(unsigned k,const KeyMap& global)const{
        if(!valid(k))return 0;
        if(direct(k)!=automatic)return direct(k);
        unsigned v=0;
        if(k>=padBase)v=k-padBase+1;
        else for(unsigned i=0;i<14;i++)if(baseKeys[i]==k)v=global.slot[i];
        if(!v)return 0;
        for(unsigned i=k>=padBase?padBase:0,end=k>=padBase?width:padBase;i<end;i++)
            if(direct(i)==v)return 0;
        return v;
    }
    bool set(unsigned k,unsigned v,const KeyMap& global) {
        if(!valid(k)||v>14)return false;
        const auto old=slot(k,global);
        if(v && v!=old) {
            for(unsigned i=k>=padBase?padBase:0,end=k>=padBase?width:padBase;i<end;++i)
                if(i!=k && valid(i) && slot(i,global)==v){code[i]=char('A'+old);break;}
        }
        code[k]=char('A'+v);
        return true;
    }
};
inline bool verify(const char* data,size_t n,bool hints=false){
    if(!n)return true;
    if(!data||n>maxProfiles*record||n%record)return false;
    for(size_t at=0;at<n;at+=record) {
        if(data[at+record-1]!='\n'||!identifier(data+at)||!Profile::check(data+at+idLen,hints))return false;
        for(size_t i=0;i<at;i+=record)if(!memcmp(data+at,data+i,idLen))return false;
    }
    return true;
}
inline size_t locate(const char* data,size_t size,const char* id) {
    for(size_t i=0;i+record<=size;i+=record)if(!memcmp(data+i,id,idLen))return i;
    return size;
}
inline void encode(char* at,const char* id,const Profile& p){
    memcpy(at,id,idLen);memcpy(at+idLen,p.code,width);at[record-1]='\n';
}
}}
