#pragma once
#include "../rt/mod_routes.h"
#include "win.h"
#include "../../host/ui/typing.h"
#include "host_api.h"
#include "../../host/ui/pad.h"
namespace vp { namespace pe {
inline permod::Owner* caller_owner(const void* from){
    const auto* m=module_at(from);
    return m?permod::lookup(m->name):nullptr;
}
inline int mapped_key(const void* from,unsigned vk,bool consume=true){
    auto* o=caller_owner(from);
    if (vk<256 && typing_down(vk))return 0x8001;
    if(!o || !permod::valid(vk) || vk>=256)return consume?host_key(vk):host_key_held(vk)?0x8000:0;
    keyask_asked(vk);
    const int routed=permod::poll(o,vk,consume);
    if(routed>=0)return routed;
    return consume?host_key(vk):host_key_held(vk)?0x8000:0;
}
inline uint32_t pad_for(const void* from,uint32_t bits){
    auto* o=caller_owner(from);
    if(!o)return bits;
    uint32_t out=bits;
    for(unsigned i=0;i<14;i++){
        unsigned v=o->map.direct(permod::padBase+i);
        if(v==permod::automatic)continue;
        const auto mask=pckey_default(i).button;
        if(v && (bits&pckey_default(v-1).button))out|=mask;else out&=~mask;
    }
    return out;
}
}}
