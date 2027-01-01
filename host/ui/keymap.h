// Logical PC key -> one-based Touch partner. Zero leaves the action unbound.
// H / Touch+Options is a dedicated loader route outside the editable slots.
#pragma once
#include <stdint.h>
#include <stddef.h>
namespace vp {
struct KeyMap {
    static constexpr unsigned count = 14;
    static constexpr const char* path = "mods/PadKeys.dat";
    static constexpr const char* disk = "mods+padkeys.dat";
    uint8_t slot[count] = {1,2,3,4,5,6,7,8,9,10,11,12,13,14};
    bool assign(unsigned row, unsigned value) {
        if (row >= count || value > count) return false;
        if (value) for (auto& s : slot) if (s == value) { s = slot[row]; break; }
        slot[row] = static_cast<uint8_t>(value);
        return true;
    }
    constexpr uint64_t pack() const {
        uint64_t word = 0;
        for (unsigned i = 0; i < count; i++) word |= uint64_t(slot[i]) << (4*i);
        return word;
    }
    static KeyMap unpack(uint64_t word) {
        KeyMap m;
        for (auto& s : m.slot) { s = word & 15; word >>= 4; }
        return m;
    }
    // Fixed size on disk and over the launcher's command channel.
    bool decode(const char* data, size_t n) {
        if (!data || n != count) return false;
        KeyMap m;
        unsigned seen = 0;
        for (auto& s : m.slot) {
            const unsigned v = static_cast<unsigned>(*data++ - 'A');
            if (v > count || (v && (seen & (1u << v)))) return false;
            s = static_cast<uint8_t>(v);
            seen |= 1u << v;
        }
        *this = m;
        return true;
    }
    void encode(char (&out)[count+1]) const {
        for (unsigned i = 0; i < count; i++) out[i] = static_cast<char>('A' + slot[i]);
        out[count] = 0;
    }
};
KeyMap pckeys_map();
void pckeys_apply(const KeyMap& map);
}
