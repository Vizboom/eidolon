#!/bin/sh
# Compiles the engine-free core with strict warnings and runs its checks. Needs clang++ or g++, not Unreal.
set -e
cd "$(dirname "$0")"
OUT="$(mktemp -d)"
trap 'rm -rf "$OUT"' EXIT
"${CXX:-clang++}" -std=c++14 -O1 -Wall -Wextra -Wshadow -Werror CoreTest.cpp ../Source/Eidolon/Core/EidolonCore.cpp ../Source/Eidolon/Core/EidolonRig.cpp ../Source/Eidolon/Core/EidolonSound.cpp -o "$OUT/coretest"
"$OUT/coretest"
"${CXX:-clang++}" -std=c++14 -O1 -Wall -Wextra -Wshadow -Werror UiTest.cpp ../Source/Eidolon/Core/EidolonCore.cpp ../Source/Eidolon/Core/EidolonLoot.cpp ../Source/Eidolon/Core/EidolonTalents.cpp ../Source/Eidolon/Core/EidolonUI.cpp -o "$OUT/uitest"
"$OUT/uitest"
"${CXX:-clang++}" -std=c++14 -O1 -Wall -Wextra -Wshadow -Werror LootTest.cpp ../Source/Eidolon/Core/EidolonCore.cpp ../Source/Eidolon/Core/EidolonLoot.cpp ../Source/Eidolon/Core/EidolonTalents.cpp -o "$OUT/loottest"
"$OUT/loottest"
