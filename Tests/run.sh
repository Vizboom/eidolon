#!/bin/sh
# Compiles the engine-free core with strict warnings and runs its checks, all at once. Needs clang++ or g++, not Unreal.
cd "$(dirname "$0")" || exit 1
OUT="$(mktemp -d)"
trap 'rm -rf "$OUT"' EXIT
CORE=../Source/Eidolon/Core
check() # name, then the core files it needs
{
	NAME="$1"; shift
	"${CXX:-clang++}" -std=c++14 -O1 -Wall -Wextra -Wshadow -Werror "$NAME.cpp" "$@" -o "$OUT/$NAME" && "$OUT/$NAME"
}
check CoreTest $CORE/EidolonCore.cpp $CORE/EidolonRig.cpp $CORE/EidolonHound.cpp $CORE/EidolonSound.cpp > "$OUT/core.txt" 2>&1 & CORE_JOB=$!
check UiTest $CORE/EidolonCore.cpp $CORE/EidolonLoot.cpp $CORE/EidolonQuests.cpp $CORE/EidolonTalents.cpp $CORE/EidolonUI.cpp > "$OUT/ui.txt" 2>&1 & UI_JOB=$!
check LootTest $CORE/EidolonCore.cpp $CORE/EidolonLoot.cpp $CORE/EidolonQuests.cpp $CORE/EidolonTalents.cpp > "$OUT/loot.txt" 2>&1 & LOOT_JOB=$!
check SpellTest $CORE/EidolonCore.cpp $CORE/EidolonSpells.cpp > "$OUT/spells.txt" 2>&1 & SPELL_JOB=$!
check HoundTest $CORE/EidolonCore.cpp $CORE/EidolonRig.cpp $CORE/EidolonHound.cpp > "$OUT/hounds.txt" 2>&1 & HOUND_JOB=$!
BAD=0
wait $CORE_JOB || BAD=1
wait $UI_JOB || BAD=1
wait $LOOT_JOB || BAD=1
wait $SPELL_JOB || BAD=1
wait $HOUND_JOB || BAD=1
cat "$OUT/core.txt" "$OUT/ui.txt" "$OUT/loot.txt" "$OUT/spells.txt" "$OUT/hounds.txt"
exit $BAD
