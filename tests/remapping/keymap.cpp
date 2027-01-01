#include "port/rt/key_editor.h"
#include "payload/manage/board.h"
#include "payload/manage/profile.h"
#include <cassert>
#include <cstdio>
#include <cstring>
#include <string>
using namespace vp;
namespace {
bool writable = true;
std::string blob;
VfsFile file{};
}
namespace vp {
bool vfs_write(const char* path,const void* data,size_t n){
    assert(!strcmp(path,KeyMap::path));
    if (!writable) return false;
    blob.assign(static_cast<const char*>(data),n);
    return true;
}
const VfsFile* vfs_bring(const char* path){
    assert(!strcmp(path,KeyMap::path));
    if (blob.empty()) return nullptr;
    file.data=blob.data();file.size=blob.size();return &file;
}
}
int main(int argc,char** argv){
    assert(argc==2);
    std::string dir=argv[1];
    KeyMap standard;
    const auto initial=manage::keys_read(dir);
    assert(initial=="BCDEFGHIJKLMNO");
    char text[KeyMap::count+1];
    for(unsigned i=0;i<KeyMap::count;++i)for(unsigned j=0;j<=KeyMap::count;++j){
        KeyMap m;
        assert(m.assign(i,j));m.encode(text);
        KeyMap copy;
        assert(copy.decode(text,14)&&copy.pack()==m.pack());
        if(j)assert(m.slot[j-1]==i+1);
        pckeys_apply(copy);
        assert(!strcmp(pckey(i).shown,j?pckey_default(j-1).shown:"Unbound"));
        assert(pckey(14).button==kPadOptions);
        auto physical=j?j:i+1;
        const uint32_t contact=kPadPanel|pckey_default(physical-1).button;
        pckeys_forget(0);
        const auto pressed=pckeys_frame(contact,10);
        assert(pressed.down==(j?1u<<i:0));
        pckeys_apply(standard);
        assert(pckeys_frame(0,50).up==pressed.down);
        const auto wheel=pckeys_frame(kPadL1,51);
        assert(!wheel.down && !(wheel.hide & kPadL1));
        assert(!pckeys_frame(kPadL1|kPadR1,70).down);
        pckeys_forget(0);
    }
    assert(!standard.assign(14,1)&&!standard.assign(2,15));
    const auto word=standard.pack();
    assert(!standard.decode("BBCDEFGHIJKLMN",14));
    assert(!standard.decode("PAAAAAAAAAAAAA",14));
    assert(!standard.decode("AAAA",4)&&standard.pack()==word);
    controls::Editor editor;
    editor.begin(); editor.step(kPadLeft);assert(editor.dirty());
    writable=false;editor.step(kPadCross);assert(editor.failed&&pckeys_map().pack()==word);
    writable=true;editor.step(kPadCross);assert(editor.saved&&!editor.dirty());
    assert(!pckey(0).button);
    editor.step(kPadTriangle);editor.step(kPadCross);
    assert(pckeys_map().pack()==word);
    editor.step(kPadRight);editor.step(kPadCross);
    assert(pckey(0).button==kPadRight);
    char out[64];assert(!strcmp(pckeys_text("F1",out,sizeof out),"Touch+Right"));
    auto cmd="keys "+initial+blob;
    manage::Order order;
    assert(manage::read_order(cmd.data(),cmd.size(),&order));
    assert(order.verb==manage::Verb::Keys&&order.before==initial&&order.after==blob);
    assert(!manage::read_order(cmd.data(),cmd.size()-1,&order));
    assert(manage::keys_write(dir,blob)&&manage::keys_read(dir)==blob);
    assert(!manage::keys_write(dir,"not-valid")&&manage::keys_read(dir)==blob);
    const auto persisted=blob;
    blob.clear();assert(restore_keymap()&&pckeys_map().pack()==word);
    blob=manage::keys_read(dir);
    assert(restore_keymap()&&pckey(0).button==kPadRight);
    assert(save_keymap(pckeys_map())&&blob==persisted);
    blob="bad";assert(!restore_keymap()&&pckeys_map().pack()==word);
    assert(manage::read_order("off 22",6,&order)&&order.id==22&&order.verb==manage::Verb::Off);
    assert(manage::Board{}.json("",manage::Meter{},0).find("\"keys\":")!=std::string::npos);
    puts("PASS 210 slot choices, gesture ownership, held releases, UI save, malformed input and persistence");
}
