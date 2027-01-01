// Link with port/rt/vfs.cpp to exercise memory-backed writes without a disk.
#include "port/rt/vfs.h"
#include "port/rt/vfs_disk.h"
#include <cassert>
#include <cstring>
#include <cstdio>
#include <cstdlib>
namespace vp {
int disk_find(const char*) {return -1;}
VpDiskFile* disk_at(int) {return nullptr;}
int64_t disk_read(int,uint64_t,void*,size_t){return -1;}
}
int main(){
    using namespace vp;
    const char* key="mods/profile.dat";
    char bytes[1024];
    memset(bytes,'x',sizeof bytes);
    assert(vfs_write(key,bytes,sizeof bytes));
    assert(vfs_write_at(key,2000,"ok",2));
    auto* f=vfs_find(key);
    assert(f && !f->changing && f->size==2002 && !memcmp(f->data,bytes,sizeof bytes));
    for(unsigned i=1024;i<2000;i++)assert(f->data[i]==0);
    assert(!memcmp(f->data+2000,"ok",2));
    assert(!vfs_write_at(key,SIZE_MAX,"a",1));
    assert(!vfs_resize(key,1ull<<34));
    assert(!f->changing && f->size==2002 && f->data[2001]=='k');
    assert(vfs_write(key,"a",1) && f->size==1 && *f->data=='a');
    assert(vfs_write(key,nullptr,0) && f->size==0 && !f->changing);
    assert(vfs_remove(key) && !vfs_find(key));
    assert(vfs_write_at(key,3,"b",1));
    f=vfs_find(key);
    assert(f && f->size==4 && !memcmp(f->data,"\0\0\0b",4));
    puts("PASS memory save replacement, growth, rejected size, sparse write, remove and reopen");
}
