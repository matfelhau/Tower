#!/usr/bin/env bash
# Bygger spillkjernen uten Unreal og kjører alle testene samtidig. Kjøres fra hvor som helst: tests/kjor.sh
# Feiler hvis en test feiler, en helt sitter fast, eller tower.bin mangler.
set -u
cd "$(dirname "$0")/.."
out=$(mktemp -d); trap 'rm -rf "$out"' EXIT
src=(unreal/Source/Tower/Core/*.cpp)
flags=(-std=c++17 -O2 -Iunreal/Source/Tower/Core -pthread)
[ "$(stat -c %s unreal/Content/Tower/tower.bin)" -gt 100000 ] || { echo "tower.bin er ikke hentet. Kjør: git lfs pull"; exit 1; }
[ "$(stat -c %s unreal/Content/Tower/sound.bin)" -gt 100000 ] || { echo "sound.bin er ikke hentet. Kjør: git lfs pull"; exit 1; }
# Har en tegning blitt endret uten å bli pakket, vises den gamle i spillet
if python3 -c "import numpy, PIL" 2>/dev/null; then python3 tools/unreal/pack.py --check || exit 1; fi

"${CXX:-g++}" "${flags[@]}" tests/core.cpp "${src[@]}" -o "$out/core" & a=$!
"${CXX:-g++}" "${flags[@]}" -fno-access-control tests/play.cpp "${src[@]}" -o "$out/play" & b=$!
"${CXX:-g++}" "${flags[@]}" tests/dev.cpp "${src[@]}" -o "$out/dev" & c=$!
"${CXX:-g++}" "${flags[@]}" -fno-access-control tests/forbedring.cpp "${src[@]}" -o "$out/forbedring" & d=$!
wait $a && wait $b && wait $c && wait $d || { echo "Bygget feilet"; exit 1; }

mkdir "$out/bilder"
jobs=("core gen" "core audio" "core input $out/bilder" "dev" "forbedring")
for g in fiender utgang sjefer dorer kontroll skjerm lagring helter likt; do jobs+=("play $g"); done
for d in 0 1 2; do for h in warrior wizard hunter; do jobs+=("core bot $h $d"); done; done

one() {
	name=$(echo "$2" | cut -d' ' -f1-4 | tr ' /' '__')
	# shellcheck disable=SC2086
	timeout 300 "$1"/$2 > "$1/$name.log" 2>&1; code=$?
	if [ $code -ne 0 ] || grep -q 'SITTER FAST' "$1/$name.log"; then echo "FEIL  $2 (kode $code)"; cat "$1/$name.log"; exit 1; fi
	echo "ok    $2"; grep '^kjent' "$1/$name.log"; exit 0
}
export -f one
printf '%s\n' "${jobs[@]}" | xargs -P "$(nproc)" -I{} bash -c 'one "$0" "$1"' "$out" {} && echo "Alle testene er grønne" || { echo "Noe feilet"; exit 1; }
