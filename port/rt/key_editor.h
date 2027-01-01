#pragma once
#include "host_api.h"
#include "keymap_store.h"
#include "../../host/ui/pad.h"
#include "../../host/ui/pckeys.h"

namespace vp {
namespace controls {
constexpr uint32_t white=0xfff6edff, muted=0xd3c9e6ff, accent=0x8af3e2ff, warning=0xffbe82ff;
inline void label(const char* name, float y, uint32_t color, float size=0.024f) {
    host_text(name, 0.287f, y, size, color, 0);
}
inline void frame(const char* title, const char* hint, const char* message, bool failed) {
    host_rect(.26f,.107f,.48f,.79f,0x100d20f7);
    host_rect(.26f,.107f,.48f,.006f,0xff548fff);
    label("MOD CONTROLS",.144f,accent,.021f);
    label(title,.177f,white,.042f);
    label(hint,.245f,muted,.0215f);
    label(message,.752f,failed ? warning : accent,.0215f);
    host_rect(.287f,.806f,.426f,.0015f,0x635976ff);
    label("Left / Right   Change      Square   Clear      Triangle   Reset",.82f,white,.020f);
    label("X   Save       Circle   Back",.851f,muted,.020f);
}
inline void line(unsigned row, bool selected, const char* name, const char* shortcut) {
    const float y = .302f + .062f * row;
    if (selected) {
        host_rect(.274f,y-.008f,.452f,.052f,0x49335dff);
        host_rect(.274f,y-.008f,.003f,.052f,accent);
    }
    label(name,y,selected ? white : muted);
    host_text(shortcut,.711f,y,.024f,selected ? accent : white,2);
}
struct Editor {
    KeyMap draft;
    unsigned row = 0;
    bool saved = false, failed = false;
    void begin() { draft = pckeys_map(); row = 0; saved = failed = false; }
    bool dirty() const { return draft.pack() != pckeys_map().pack(); }
    void step(uint32_t hit) {
        if (hit & kPadUp) row = (row + KeyMap::count - 1) % KeyMap::count;
        if (hit & kPadDown) row = (row + 1) % KeyMap::count;
        if (hit & kPadCross) {
            saved = save_keymap(draft);
            failed = !saved;
            return;
        }
        if (hit & (kPadLeft|kPadRight|kPadSquare|kPadTriangle)) {
            saved = failed = false;
            if (hit & kPadTriangle) draft = KeyMap{};
            else if (hit & kPadSquare) draft.assign(row,0);
            else draft.assign(row,(draft.slot[row] + (hit & kPadLeft ? 14 : 1)) % 15);
        }
    }
    void draw(const char* pageHint) const {
        frame("PC key shortcuts",pageHint,failed ? "Save failed. Try again." : saved ? "Saved" :
            dirty() ? "Unsaved changes. Occupied shortcuts swap." : "Global mapping. Touch+Options stays assigned to H.",failed);
        const unsigned top = row < 7 ? 0 : 7;
        for (unsigned i=top; i<top+7; i++) {
            const unsigned n = draft.slot[i];
            line(i-top, i==row, pckey_default(i).name, n ? pckey_default(n-1).shown : "Unbound");
        }
    }
};
}
}
