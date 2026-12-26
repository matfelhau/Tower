#!/usr/bin/env bash
# Bygger spillkjernen uten Unreal og kjører alle testene samtidig. Kjøres fra hvor som helst: tests/kjor.sh
# Feiler hvis en test feiler, en helt sitter fast, eller tower.bin mangler.
set -u
cd "$(dirname "$0")/.."
out=$(mktemp -d); trap 'rm -rf "$out"' EXIT
src=(unreal/Source/Tower/Core/*.cpp)
[ "$(stat -c %s unreal/Content/Tower/tower.bin)" -gt 100000 ] || { echo "tower.bin er ikke hentet. Kjør: git lfs pull"; exit 1; }
[ "$(stat -c %s unreal/Content/Tower/sound.bin)" -gt 100000 ] || { echo "sound.bin er ikke hentet. Kjør: git lfs pull"; exit 1; }
# Har en tegning blitt endret uten å bli pakket, vises den gamle i spillet
if python3 -c "import numpy, PIL" 2>/dev/null; then python3 tools/unreal/pack.py --check || exit 1; fi

# Kjernen bygges én gang og deles av testene. Bare core og dev ser ikke inn i det private.
compile() {
	private=""; case "$2" in tests/play.cpp|tests/forbedring.cpp|tests/horde.cpp|tests/codex_*.cpp|tests/trapp.cpp) private=-fno-access-control;; esac
	"${CXX:-g++}" -std=c++17 -O2 -Iunreal/Source/Tower/Core -pthread $private -c "$2" -o "$1/$(dirname "$2" | tr '/' '_')_$(basename "$2" .cpp).o"
}
export -f compile
tests=(core play dev forbedring horde codex_souls codex_lang codex_input trapp)
printf '%s\n' "${tests[@]/%/.cpp}" | sed 's|^|tests/|' | cat - <(printf '%s\n' "${src[@]}") | xargs -P "$(nproc)" -I{} bash -c 'compile "$0" "$1"' "$out" {} || { echo "Bygget feilet"; exit 1; }
for t in "${tests[@]}"; do "${CXX:-g++}" "$out/tests_$t.o" "$out"/unreal_*.o -o "$out/$t" -pthread || { echo "Bygget feilet"; exit 1; }; done

# Echoes setter i gang hverandre. Derfor kjøres de også med minnesjekk, som finner feil som ellers bare av og til krasjer
mkdir "$out/minne"
printf '%s\n' tests/play.cpp tests/horde.cpp "${src[@]}" | xargs -P "$(nproc)" -I{} bash -c '"${CXX:-g++}" -std=c++17 -O1 -g1 -fsanitize=address -fno-access-control -Iunreal/Source/Tower/Core -pthread -c "$1" -o "$0/minne/$(basename "$1" .cpp).o"' "$out" {} && mkdir "$out/minne/prover" && mv "$out"/minne/{play,horde}.o "$out/minne/prover" && "${CXX:-g++}" -fsanitize=address "$out"/minne/*.o "$out/minne/prover/play.o" -o "$out/minnesjekk" -pthread && "${CXX:-g++}" -fsanitize=address "$out"/minne/*.o "$out/minne/prover/horde.o" -o "$out/hordeminne" -pthread || { echo "Bygget med minnesjekk feilet"; exit 1; }

mkdir "$out/bilder"
jobs=("core gen" "core audio" "core input $out/bilder" "dev" "forbedring" "horde" "codex_souls 1 3" "codex_souls 4 6" "codex_souls 7 9" "codex_souls 10 12" "codex_lang" "codex_input" "minnesjekk echoes" "minnesjekk stair" "hordeminne" "trapp warrior 50" "trapp wizard 50" "trapp hunter 50")
for g in fiender utgang sjefer dorer kontroll skjerm vindu lagring helter likt kister opprydding evner echoes stair; do jobs+=("play $g"); done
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
