#!/bin/sh
set -eu
cd "$(dirname "$0")/../.."
dir="$(mktemp -d)"
trap 'rm -rf "$dir"' EXIT
${CXX:-c++} -std=c++17 -I. -Ihost/ui -Iport/rt -ffunction-sections -fdata-sections tests/remapping/keymap.cpp host/ui/pckeys.cpp host/ui/pcwords.cpp host/ui/keyask.cpp host/ui/padwords.cpp payload/manage/board.cpp -Wl,--gc-sections -o "$dir/test"
"$dir/test" "$dir/save"
node tests/remapping/launcher.js

${CXX:-c++} -std=c++17 -I. -Ihost/ui -Iport/rt -ffunction-sections -fdata-sections tests/remapping/mods.cpp port/dll/mod_list.cpp host/ui/pckeys.cpp host/ui/pcwords.cpp host/ui/keyask.cpp host/ui/padwords.cpp payload/manage/board.cpp -Wl,--gc-sections -o "$dir/mods"
"$dir/mods" "$dir/profiles"
