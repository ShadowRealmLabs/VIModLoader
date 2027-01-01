#pragma once
#include "../../host/ui/keymap.h"
#include "vfs.h"
namespace vp {
inline bool restore_keymap() {
    KeyMap map;
    const auto* file = vfs_bring(KeyMap::path);
    const bool ok = !file || map.decode(file->data, file->size);
    pckeys_apply(map);
    return ok;
}
inline bool save_keymap(const KeyMap& map) {
    char text[KeyMap::count+1];
    map.encode(text);
    if (!vfs_write(KeyMap::path, text, KeyMap::count)) return false;
    pckeys_apply(map);
    return true;
}
}
