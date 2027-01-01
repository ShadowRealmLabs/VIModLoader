// Input overrides belong to an installed unit, never to a display name.
// This header is also built by the portable, host-only regression tests.
#pragma once
#include "../../host/ui/mod_profile.h"
#include "../../host/ui/pckeys.h"
#include "../../host/ui/keyask.h"
#include "../../host/ui/typing.h"
#include "../dll/mod_list.h"
#include "vfs.h"
#include <stdlib.h>
#if !__STDC_HOSTED__
extern "C" void* malloc(size_t);
extern "C" void free(void*);
#endif
namespace vp { namespace permod {
struct Pair { uint8_t main, extra; };
struct Owner {
    char id[idLen+1];
    const ListedMod* mod;
    Profile map, seen;
    uint8_t pending[256];
    Pair held[14], released[14];
    bool ambiguous;
    bool wants(unsigned key) const {
        for(const auto& h:held)if(h.main==key||h.extra==key)return true;
        return false;
    }
};
inline Owner* catalog;
inline int count;
inline bool invalid, updated;
inline uint32_t lastHint;
inline bool standard, polled;
inline int eventSlot=-1;
inline unsigned eventLane;
inline const void* relay;
using Handler=void (*)(uint32_t,uint16_t,uint8_t,int,int,int,int);
inline Handler listener;
struct Link {char leaf[kModName]; Owner* owner;};
inline Link links[256];
inline unsigned used;
inline bool same_leaf(const char* a,const char* b) {
    auto fold = [](char c) {return c>='A' && c<='Z'?c+32:int(c);};
    while (*a && fold(*a)==fold(*b)) {++a; ++b;}
    return *a==*b;
}
inline Owner* lookup(const char* name) {
    if(!name)return nullptr;
    for(unsigned i=0;i<used;i++)if(same_leaf(name,links[i].leaf)){
        auto* p=links[i].owner;
        return p && !p->ambiguous?p:nullptr;
    }
    return nullptr;
}
inline void remember(Owner* p,unsigned vk){
    if(p && valid(vk) && __atomic_exchange_n(&p->seen.code[vk],'A',__ATOMIC_RELAXED)!='A')
        __atomic_store_n(&updated,true,__ATOMIC_RELEASE);
}
inline void restore(Owner& o,const VfsFile* f,bool hints){
    auto& target=hints?o.seen:o.map;
    target.reset();
    if(!f)return;
    const auto i=locate(f->data,f->size,o.id);
    if(i<f->size)memcpy(target.code,f->data+i+idLen,width);
}
inline void init(ModList* list) {
    if(!list || !list->count || catalog)return;
    catalog=static_cast<Owner*>(malloc(list->count*sizeof(Owner)));
    if(!catalog)return;
    memset(catalog,0,list->count*sizeof(Owner));
    auto* input=vfs_bring(path);
    auto* found=vfs_bring(discovery);
    invalid=input && !verify(input->data,input->size);
    if(found && !verify(found->data,found->size,true))found=nullptr;
    count=list->count;
    for(int i=0;i<count;i++){
        Owner& o=catalog[i]; const auto& m=list->mod[i];o.mod=&m;
        identity(m.key,m.usb,o.id);
        restore(o,invalid?nullptr:input,false);restore(o,found,true);
        o.ambiguous=!m.modules[0] || strlen(m.key)>=kModKey-1 || strlen(m.modules)>=kModModules-1;
        for(int j=0;j<i;j++)if(!strcmp(o.id,catalog[j].id))o.ambiguous=catalog[j].ambiguous=true;
        if(!m.is_on)continue;
        size_t at=0; char leaf[kModName];
        while(mods_module(m,&at,leaf)){
            if(!*leaf||strlen(leaf)>=kModName-1||used==256){o.ambiguous=true;break;}
            bool duplicate=false;
            for(unsigned j=0;j<used;j++)if(same_leaf(leaf,links[j].leaf)){
                duplicate=true;
                if(links[j].owner!=&o){
                    if(links[j].owner)links[j].owner->ambiguous=true;
                    o.ambiguous=true;links[j].owner=nullptr;
                }
                break;
            }
            if(!duplicate){strcpy(links[used].leaf,leaf);links[used++].owner=&o;}
        }
    }
}
inline void start(){
    if(catalog)return;
    size_t n=0;char* text=vfs_load("vimodloader/mods.txt",&n);
    if(!text)return;
    auto* list=static_cast<ModList*>(malloc(sizeof(ModList)));
    if(list){mods_read(list,text,n);init(list);if(!catalog)free(list);}
    free(text);
}
inline bool save(Owner& o,const Profile& before,const Profile& after){
    if(invalid||o.ambiguous||!Profile::check(after.code))return false;
    auto* f=vfs_bring(path);
    const size_t n=f?f->size:0;
    const char* data=f?f->data:nullptr;
    if(!verify(data,n))return false;
    const size_t i=locate(data,n,o.id);
    const size_t len=n+(i==n?record:0);
    if(len>record*maxProfiles || (i<n?memcmp(data+i+idLen,before.code,width)!=0:!before.empty()))return false;
    auto* out=static_cast<char*>(malloc(len));
    if(!out)return false;
    if(n)memcpy(out,data,n);
    encode(out+i,o.id,after);
    const bool ok=vfs_write(path,out,len);
    free(out);
    if(ok)o.map=after;
    return ok;
}
// Cache API queries and declarations only. No history of player input.
inline void flush(uint32_t now){
    if(now-lastHint<5000 || !__atomic_exchange_n(&updated,false,__ATOMIC_ACQ_REL))return;
    lastHint=now;
    auto* out=static_cast<char*>(malloc(count*record));
    if(!out){__atomic_store_n(&updated,true,__ATOMIC_RELEASE);return;}
    size_t n=0;
    for(int i=0;i<count;i++){
        auto& o=catalog[i];if(o.ambiguous)continue;
        Profile p;
        for(unsigned j=0;j<width;j++)p.code[j]=__atomic_load_n(o.seen.code+j,__ATOMIC_RELAXED);
        if(!p.empty())encode(out+n,o.id,p),n+=record;
    }
    if(n && !vfs_write(discovery,out,n))__atomic_store_n(&updated,true,__ATOMIC_RELEASE);
    free(out);
}
inline Pair resolve(const Profile& p,unsigned slot,const KeyMap& global){
    for(unsigned k=8;k<256;k++)if(p.direct(k)==slot+1)return {uint8_t(k),0};
    for(unsigned i=0;i<14;i++)if(global.slot[i]==slot+1){
        const auto a=baseKeys[i],b=keyask_extra(i);
        return {uint8_t(p.direct(a)==automatic?a:0),uint8_t(b && p.direct(b)==automatic?b:0)};
    }
    return {};
}
inline uint16_t live;
inline void edge(unsigned slot,bool up,const KeyMap& map){
    if(up)live&=~(1u<<slot);else live|=1u<<slot;
    for(int i=0;i<count;i++){
        auto& o=catalog[i];
        if(o.ambiguous||!o.mod->is_on)continue;
        if(up){o.released[slot]=o.held[slot];o.held[slot]={};continue;}
        const auto p=resolve(o.map,slot,map);
        o.held[slot]=p;
        if(p.main)o.pending[p.main]=1;
        if(p.extra)o.pending[p.extra]=1;
    }
}
inline void forget_pressed(){
    for(int i=0;i<count;i++)memset(catalog[i].pending,0,sizeof catalog[i].pending);
}
inline void deliver(uint16_t up,uint16_t down,Handler handler,const KeyMap& gesture){
    if(!catalog)return;
    for(int i=0;i<14;i++){
        for(int release=1;release>=0;--release){
            if(!(((release?up:down)>>i)&1))continue;
            edge(i,release,gesture);
            if(!handler || handler!=listener)continue;
            eventSlot=i;
            for(eventLane=0;eventLane<2;eventLane++)
                handler(0,1,0,0,0,release,release);
            eventSlot=-1;
        }
    }
}
inline unsigned event(const char* owner,unsigned key,bool up) {
    auto* o=lookup(owner);
    if(eventSlot>=0){
        if(!o)return 0;
        const auto& p=up?o->released[eventSlot]:o->held[eventSlot];
        return eventLane?p.extra:p.main;
    }
    if(!o || !valid(key))return key;
    if(standard)return 0;
    if(typing_down(key))return key;
    return o->map.direct(key)==0 || ((key=='H'||keyask_slot(key)==14) && o->map.direct(key)!=automatic)?0:key;
}
inline int poll(Owner* o,unsigned vk,bool consume=true){
    if(!o||vk>=256||!valid(vk))return -1;
    __atomic_store_n(&polled,true,__ATOMIC_RELEASE);
    remember(o,vk);
    bool held=o->wants(vk);
    if(!held && !o->pending[vk] && o->map.direct(vk)==automatic && (vk=='H' || keyask_slot(vk)==14))return -1;
    const int state=(held?0x8000:0)|o->pending[vk];
    if(consume)o->pending[vk]=0;
    return state;
}
// XInput bit order differs from the DualSense order. Only change the copy
// returned to this module. Keep stick axes, system buttons and trigger pressure.
constexpr uint16_t masks[]={1,8,2,4,0x8000,0x2000,0x1000,0x4000,0x100,0x200,0,0,0x40,0x80};
inline void pad(Owner* o,void* ptr){
    if(!o||!ptr)return;
    struct Cell{uint16_t bits;uint8_t lt,rt;};
    Cell in;memcpy(&in,ptr,sizeof in); Cell out=in;
    for(unsigned i=0;i<14;i++){
        unsigned j=o->map.direct(padBase+i);
        if(j==automatic)continue;
        unsigned value=0;
        if(j){--j;value=j==10?in.lt:j==11?in.rt:in.bits&masks[j]?255:0;}
        if(i==10)out.lt=uint8_t(value);
        else if(i==11)out.rt=uint8_t(value);
        else if(value>30)out.bits|=masks[i];else out.bits&=~masks[i];
    }
    memcpy(ptr,&out,sizeof out);
}
}}
