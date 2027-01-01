// End-to-end profile test with synthetic modules and a memory-backed save.
#include "port/rt/owner_editor.h"
#include "payload/manage/board.h"
#include "payload/manage/mod_profiles.h"
#include <cassert>
#include <string>
#include <fstream>
#include <vector>
using namespace vp;
namespace pm = vp::permod;
namespace {
std::string data, hints;
VfsFile diskFile{}, hintFile{};
bool writable=true;
std::vector<int> first, second;
void callback(uint32_t k,uint16_t,uint8_t,int,int,int,int up) {
    auto record=[&](const char* mod,std::vector<int>& keys) {
        if(auto v=pm::event(mod,k,up)) keys.push_back(up?-int(v):int(v));
    };
    record("a.dll",first);
    record("b.asi",second);
}
}
namespace vp {
bool typing_down(uint32_t){return false;}
const VfsFile* vfs_bring(const char* file) {
    const bool hint=!strcmp(file,pm::discovery);
    auto& raw=hint?hints:data;auto& disk=hint?hintFile:diskFile;
    if(raw.empty())return nullptr;
    disk.data=raw.data();disk.size=raw.size();return &disk;
}
bool vfs_write(const char* file,const void* bytes,size_t n){
    if(!writable)return false;
    (!strcmp(file,pm::path)?data:hints).assign(static_cast<const char*>(bytes),n);
    return true;
}
}
int main(int argc,char** argv) {
    assert(argc==2);
    KeyMap global;
    pm::Profile p; p.reset();
    unsigned exercised=0;
    for(unsigned key=0;key<pm::width;key++)for(unsigned v=0;v<=14;v++){
        if(!pm::valid(key)){assert(!p.set(key,v,global));continue;}
        ++exercised;
        assert(p.set(key,v,global) && p.slot(key,global)==v && pm::Profile::check(p.code));
    }
    const std::string base(pm::width,'P');
    std::string dir=argv[1];
    manage::Unit u;
    u.kind=manage::Kind::Code;u.pieces={"a.dll"};u.modules={"a.dll"};u.inner="mods";
    auto id=manage::scope_id(u);
    u.live=true;assert(!id.empty() && id!=manage::scope_id(u));
    u.live=false;u.on=true;assert(id==manage::scope_id(u));
    p.reset();p.set(112,2,global);
    std::string changed(p.code,pm::width);
    auto cmd="scoped "+id+base+changed;
    manage::Order order;
    assert(manage::read_order(cmd.data(),cmd.size(),&order) && order.verb==manage::Verb::Scoped);
    assert(order.before==base && order.after==changed && order.scope==id);
    assert(!manage::read_order(cmd.data(),cmd.size()-1,&order));
    cmd[7]='/';assert(!manage::read_order(cmd.data(),cmd.size(),&order));
    cmd[7]=id[0];cmd.back()='Z';assert(!manage::read_order(cmd.data(),cmd.size(),&order));
    assert(!manage::write_profile(dir,id,base,changed));
    assert(!strcmp(manage::write_profile(dir,id,base,base),"changed"));
    assert(manage::profiles_read(dir,data));
    const char list[]="on\tMODS/A.dll\tOne\t\t\ta.dll,x.dll\non\tb.asi\tTwo\t\t\tb.asi\n"
        "off\tc.asi\tThree\t\t\tc.asi\nusb\tD\tFour\t\t\td.dll\non\tE\tFive\t\t\td.dll\n"
        "on\tmodels\tTexture\t\t\t\n";
    ModList mods{};
    mods_read(&mods,list,sizeof list-1);
    pm::init(&mods);
    assert(pm::count==6 && !pm::lookup("c.asi") && !pm::lookup("d.dll") && !pm::lookup("other"));
    auto* a=pm::lookup("A.DLL");auto* b=pm::lookup("b.asi");
    assert(a && b && a!=b && a==pm::lookup("x.dll"));
    assert(a->id==id && a->map.slot(112,global)==2 && b->map.empty());
    pm::listener=&callback;
    auto tick=[&](uint32_t bits){
        const auto f=pckeys_frame(bits,123);
        pm::deliver(f.physicalUp,f.physicalDown,&callback,KeyMap::unpack(f.gesture));
    };
    tick(kPadL1);tick(0);
    assert(first.empty() && second.empty());
    tick(kPadPanel);tick(kPadPanel|kPadUp);
    assert(pm::poll(a,113)==0x8001 && pm::poll(a,113)==0x8000);
    assert(pm::poll(a,112)==0 && pm::poll(b,112)==0x8001);
    assert(pm::poll(b,113)==0 && pm::poll(nullptr,113)==-1);
    pm::standard=true;callback(112,1,0,0,0,0,0);pm::standard=false;
    assert(first==std::vector<int>{113} && second==std::vector<int>{112});
    pm::OwnerEditor edit;edit.begin(0);
    assert(edit.ids[0]==112 && edit.ids[1]==113);
    edit.step(kPadDown);edit.step(kPadSquare);
    writable=false;edit.step(kPadCross);
    assert(edit.failed && edit.dirty() && a->map.slot(113,global)==1);
    writable=true;edit.step(kPadCross);
    assert(edit.saved && !edit.dirty() && a->map.slot(113,global)==0);
    tick(0);assert(first.back()==-113 && second.back()==-112);
    tick(kPadPanel|kPadUp);tick(0);
    assert(first.size()==2 && second.size()==4 && !pm::poll(a,113));
    assert(!pm::save(*a,p,p));
    pm::flush(5100);
    assert(pm::verify(hints.data(),hints.size(),true));
    assert(manage::current_profile(hints,id)[112]=='A');
    const auto after=manage::current_profile(data,id);
    assert(after[113]=='A' && after[112]=='C');
    assert(!manage::write_profile(dir,id,changed,after));
    assert(!manage::write_profile(dir,b->id,base,changed));
    assert(manage::profiles_read(dir,data) && manage::current_profile(data,id)==after);
    p.reset();p.set('J',1,global);
    assert(p.slot(112,global)==0 && p.slot('J',global)==1);
    assert(pm::resolve(p,0,global).main=='J');
    p.set(pm::padBase,11,global);
    p.set(pm::padBase+7,0,global);
    a->map=p;
    struct {uint16_t bits;uint8_t lt,rt;short axis;} pad{0x4010,93,35,-555};
    pm::pad(b,&pad);assert(pad.bits==0x4010 && pad.lt==93);
    pm::pad(a,&pad);assert(pad.bits==0x11 && pad.lt==0 && pad.rt==35 && pad.axis==-555);
    edit.begin(5);assert(!edit.n);
    assert(!pm::verify(data.data(),data.size()-1));
    std::string duplicate=data+data;
    assert(!pm::verify(duplicate.data(),duplicate.size()));
    std::ofstream(dir+"/"+pm::disk)<<"bad";
    assert(!strcmp(manage::write_profile(dir,id,base,after),"savekeys"));
    assert(!manage::profiles_read(dir,data) && data=="bad");
    free(pm::catalog);
    printf("PASS %u choices, discovery, per-owner callbacks, polling, release, pads, stale and damaged saves\n",exercised);
}
