# Per-mod controls

## What the editors share

The launcher's **Mod keys** button and **Triangle** on a selected mod in the pause list edit one installation. **R1** on the pause list opens the 14 global Touchpad defaults. Use **L2 / R2** for pages in the per-mod editor. In game, press **Square** to clear one row, **Triangle** inside the editor to reset the mod, **Cross** to save or **Circle** to discard the draft. In the launcher use **Clear**, **Defaults**, **Save** and **Cancel**.

An asterisk means a module queried or declared a key. Queries can include probes for unused keys. The remaining rows allow configuration before a mod runs. A callback-only mod can listen to all keys without exposing its action names. Keys outside the 14 defaults can have automatic aliases. A manually assigned slot takes priority over automatic translations in that group. Restoring defaults removes the overrides. Touchpad + Options remains the global H shortcut. Controller overrides change the copy supplied to the mod and leave the game's controller state alone.

## Boundaries

The loader identifies a code package by its installation key and whether it runs from USB. Enabling and disabling a local package retains the profile. Moving or renaming it can create a new identity. Several files in one package can share one profile. One script runner can host several scripts under the same module identity. Distinct profiles for those scripts need input ownership information from the runner. The editor cannot infer every action in a compiled mod, change private button checks or rewrite a mod's own on-screen instructions. Global shortcut hints reflect the global translation.

The in-game list supports up to 128 entries. Packages without an input module and ambiguous runtime owners cannot be routed separately. Check for duplicate module filenames if a profile is unavailable. Back up the saves folder before testing. Use the launcher while the game is closed and allow in-game saves to sync before quitting.

## Files and validation

Under /data/viceport/saves/ the shared global profile is mods+padkeys.dat. Per-mod overrides use mods+modkeys.dat. The optional mods+keyhints.dat cache records requested virtual key numbers without input history, text, timestamps or keypress counts. It can be recreated by running mods. A corrupt override file is left alone. Close the game and back up the file before moving it aside to restore defaults.

Each record holds a 16-character lowercase hexadecimal installation ID, 270 letters and a newline. The first 256 entries are virtual keys. The final 14 cover controller buttons in Touchpad partner order. A disables an input, B through O select partners 1–14 and P inherits. Each group has at most one explicit assignment per button. The launcher validates both profiles, checks the old value and installation ID again before writing, and saves via temporary file and rename. The game uses the existing virtual save pipeline. These are separate from a mod's own settings.

## Test

Run sh tests/remapping/check.sh with C++17 and Node. For hardware testing use two independent code mods that listen for the same key. Clear that key in one mod, swap another key and verify the other mod still behaves normally. Test key-up across a held rebind, controller triggers, shared runtimes, changing USB drives and a full restart. Verify ordinary L1-first wheel navigation and Touchpad + Options.
