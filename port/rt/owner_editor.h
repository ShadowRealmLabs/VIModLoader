#pragma once
#include "key_editor.h"
#include "mod_routes.h"
#include <stdio.h>

namespace vp { namespace permod {
struct OwnerEditor {
    int index = 0;
    unsigned row = 0, n = 0;
    uint16_t ids[width];
    Profile before, draft;
    bool failed = false, saved = false;
    const Owner& owner() const { return catalog[index]; }
    bool dirty() const { return n && memcmp(before.code,draft.code,width); }
    void begin(int i) {
        n = row = 0;
        index = i;
        failed = saved = false;
        if (i < 0 || i >= count || invalid || owner().ambiguous) return;
        draft = before = owner().map;
        bool added[width] = {};
        auto add = [&](unsigned k) {
            if (valid(k) && !added[k]) ids[n++] = uint16_t(k), added[k] = true;
        };
        for (unsigned k=8;k<width;k++)
            if (owner().seen.code[k]=='A' || draft.direct(k)!=automatic) add(k);
        for (auto k:baseKeys) add(k);
        for (unsigned k=padBase;k<width;k++) add(k);
        for (unsigned k='A';k<='Z';k++) add(k);
        for (unsigned k=8;k<padBase;k++) add(k);
    }
    void step(uint32_t hit) {
        if (!n) return;
        if (hit & kPadUp) row = (row+n-1)%n;
        if (hit & kPadDown) row = (row+1)%n;
        if (hit & kPadL2) row = row>=7 ? row-7 : n-1;
        if (hit & kPadR2) row = row+7<n ? row+7 : 0;
        if (hit & kPadCross) {
            saved = !dirty() || save(catalog[index],before,draft);
            if (saved) before = draft;
            failed = !saved;
            return;
        }
        if (!(hit & (kPadLeft|kPadRight|kPadSquare|kPadTriangle))) return;
        saved = failed = false;
        if (hit & kPadTriangle) { draft.reset(); return; }
        const unsigned k = ids[row];
        const auto global = pckeys_map();
        const unsigned choice = (draft.slot(k,global) + (hit & kPadLeft ? 14 : 1)) % 15;
        draft.set(k,hit & kPadSquare ? 0 : choice,global);
    }
    void draw(bool cycle=false) const {
        char title[60], hint[96];
        const bool found = index>=0 && index<count;
        snprintf(title,sizeof title,"%.26s",found ? owner().mod->name : "Mod controls");
        snprintf(hint,sizeof hint,"%u / %u    L2 / R2   Page    %s",n ? row+1 : 0,n,
            cycle ? "L3 / R3   Mod    R1   Tabs" : "*  Requested by mod");
        controls::frame(title,hint,!n ? "Read only. No distinct input owner or invalid data." :
            failed ? "Save failed. Reopen controls and retry." : saved ? "Saved for this mod" :
            dirty() ? "Unsaved. Matching shortcuts swap within this mod." :
            "PC keys use Touch. Pad rows affect this mod only.",!n || failed);
        const auto global = pckeys_map();
        for (unsigned top=row/7*7,i=top;i<n && i<top+7;i++) {
            const unsigned k=ids[i], v=draft.slot(k,global);
            char label[40], key[24];
            const bool pad = k>=padBase;
            if (pad) snprintf(key,sizeof key,"Pad %s",pckey_default(k-padBase).shown+6);
            else if (k>=112 && k<=135) snprintf(key,sizeof key,"F%u",k-111);
            else if ((k>='A' && k<='Z') || (k>='0' && k<='9')) snprintf(key,sizeof key,"%c",int(k));
            else if (k==45 || k==36 || k==32) snprintf(key,sizeof key,"%s",k==45?"Insert":k==36?"Home":"Space");
            else keyask_name(k,key,sizeof key);
            snprintf(label,sizeof label,"%s%s",owner().seen.code[k]=='A'?"* ":"",key);
            controls::line(i-top,i==row,label,v ? pckey_default(v-1).shown+(pad?6:0) :
                draft.direct(k)==automatic?"Auto":"Unbound");
        }
    }
};
}}
