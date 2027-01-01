#pragma once
#include "catalog.h"
#include "profile.h"
#include "../../host/ui/mod_profile.h"
namespace manage {
namespace pm=vp::permod;
inline std::string scope_id(const Unit& u) {
    if(u.modules.empty()||u.pieces.empty()||u.kind!=Kind::Code)return {};
    std::string k=u.inner.empty()?u.pieces[0]:u.inner+"/"+u.pieces[0];
    if(k.empty()||k.size()>=160||k.find_first_of("\r\n\t")!=std::string::npos)return {};
    char id[pm::idLen+1];pm::identity(k.c_str(),u.live,id);return id;
}
inline bool profiles_read(const std::string& dir,std::string& text,bool hints=false){
    text.clear();
    FILE* f=fopen((dir+"/"+(hints?pm::hintsDisk:pm::disk)).c_str(),"rb");
    if(!f)return errno==ENOENT;
    text.resize(pm::maxProfiles*pm::record+1);
    auto n=fread(&text[0],1,text.size(),f);
    bool ok=!ferror(f) && feof(f) && n>0;
    fclose(f);text.resize(n);
    return ok && pm::verify(text.data(),n,hints);
}
inline std::string current_profile(const std::string& raw,const std::string& id) {
    auto i=pm::locate(raw.data(),raw.size(),id.data());
    return i<raw.size()?raw.substr(i+pm::idLen,pm::width):std::string(pm::width,'P');
}
inline const char* write_profile(const std::string& dir,const std::string& id,
                                 const std::string& before,const std::string& after) {
    std::string raw;
    if(id.size()!=pm::idLen||!pm::identifier(id.data()) || after.size()!=pm::width || !pm::Profile::check(after.data())
       || !profiles_read(dir,raw))return "savekeys";
    if(current_profile(raw,id)!=before)return "changed";
    size_t i=pm::locate(raw.data(),raw.size(),id.data());
    if(i==raw.size() && i>=pm::maxProfiles*pm::record)return "savekeys";
    raw.replace(i,pm::record,id+after+"\n");
    return store_profile(dir,pm::disk,raw.data(),raw.size())?nullptr:"savekeys";
}
}
