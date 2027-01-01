#pragma once
#include <errno.h>
#include <fcntl.h>
#include <stdio.h>
#include <sys/stat.h>
#include <unistd.h>
#include <string>
#include "../../host/ui/keymap.h"

namespace manage {
// Run in the management worker, under the same exclusion as mod changes.
// A missing file gets defaults. Malformed or unreadable files stay untouched.
inline bool read_profile(const std::string& file, std::string* data) {
    FILE* f = fopen(file.c_str(), "rb");
    if (!f) return errno == ENOENT;
    char bytes[4097];
    const auto n = fread(bytes, 1, sizeof bytes, f);
    const bool ok = n && n < sizeof bytes && !ferror(f);
    fclose(f);
    if (ok) data->assign(bytes, n);
    return ok;
}
inline bool store_profile(const std::string& dir, const char* leaf, const char* data, size_t n) {
    if (mkdir(dir.c_str(), 0755) && errno != EEXIST) return false;
    const std::string file = dir + "/" + leaf, temp = file + ".new";
    if (unlink(temp.c_str()) && errno != ENOENT) return false;
    const int fd = open(temp.c_str(), O_WRONLY | O_CREAT | O_EXCL, 0644);
    if (fd < 0) return false;
    const bool ok = write(fd, data, n) == static_cast<ssize_t>(n) && fsync(fd) == 0;
    if (close(fd) == 0 && ok && rename(temp.c_str(), file.c_str()) == 0) return true;
    unlink(temp.c_str());
    return false;
}
inline std::string keys_read(const std::string& dir) {
    std::string data;
    vp::KeyMap map;
    if (!read_profile(dir + "/" + vp::KeyMap::disk, &data) ||
        (!data.empty() && !map.decode(data.data(), data.size()))) return "";
    char text[vp::KeyMap::count+1];
    map.encode(text);
    return text;
}
inline bool keys_write(const std::string& dir, const std::string& value) {
    vp::KeyMap map;
    return map.decode(value.data(), value.size()) && store_profile(dir, vp::KeyMap::disk, value.data(), value.size());
}
}
