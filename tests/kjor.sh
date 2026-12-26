#!/usr/bin/env bash
# Bygger spillkjernen uten Unreal og kjører alle testene samtidig. Kjøres fra hvor som helst: tests/kjor.sh
# Feiler hvis en test feiler, en helt sitter fast, eller tower.bin mangler.
# tests/kjor.sh minne kjører det samme med minnesjekk: feil som ellers bare krasjer av og til, stopper testen med en gang. Tar flere ganger så lang tid.
# tests/kjor.sh minne 1/2 og tests/kjor.sh minne 2/2 kjører hver sin halvdel. Til sammen er det alle prøvene.
set -u
export kontroll="" frist=300
case "${1:-}" in
	"") ;;
	minne) kontroll="-g1 -fsanitize=address,undefined -fno-sanitize-recover=all -D_GLIBCXX_ASSERTIONS"; frist=1200;;
	*) echo "Ukjent valg: $1. Bruk tests/kjor.sh, tests/kjor.sh minne eller tests/kjor.sh minne 1/2"; exit 1;;
esac
del=${2:-1/1}
[[ "$del" =~ ^([1-9])/([1-9])$ ]] && nr=${BASH_REMATCH[1]} av=${BASH_REMATCH[2]} && [ "$nr" -le "$av" ] || { echo "Ukjent del: $del. Bruk for eksempel 1/2"; exit 1; }
cd "$(dirname "$0")/.."
out=$(mktemp -d); trap 'rm -rf "$out"' EXIT
src=(unreal/Source/Tower/Core/*.cpp)
[ "$(stat -c %s unreal/Content/Tower/tower.bin)" -gt 100000 ] || { echo "tower.bin er ikke hentet. Kjør: git lfs pull"; exit 1; }
[ "$(stat -c %s unreal/Content/Tower/sound.bin)" -gt 100000 ] || { echo "sound.bin er ikke hentet. Kjør: git lfs pull"; exit 1; }
# Har en tegning blitt endret uten å bli pakket, vises den gamle i spillet
if python3 -c "import numpy, PIL" 2>/dev/null; then python3 tools/unreal/pack.py --check || exit 1; fi

# Kjernen bygges én gang og deles av testene. Bare core og dev ser ikke inn i det private.
compile() {
	private=""; case "$2" in tests/play.cpp|tests/forbedring.cpp|tests/horde.cpp|tests/spree.cpp|tests/queen.cpp|tests/choir.cpp|tests/named.cpp|tests/robber.cpp|tests/lys.cpp|tests/codex_*.cpp|tests/trapp.cpp) private=-fno-access-control;; unreal/*) private=-Werror=shadow;; esac # kompilatoren til Unreal stopper på navn som skjuler et medlem
	# shellcheck disable=SC2086
	"${CXX:-g++}" -std=c++17 -O2 $kontroll -Iunreal/Source/Tower/Core -pthread $private -c "$2" -o "$1/$(dirname "$2" | tr '/' '_')_$(basename "$2" .cpp).o"
}
export -f compile
tests=(core play dev look forbedring horde spree lys choir queen named robber codex_souls codex_lang codex_input codex_lagring trapp)
printf '%s\n' "${tests[@]/%/.cpp}" | sed 's|^|tests/|' | cat - <(printf '%s\n' "${src[@]}") | xargs -P "$(nproc)" -I{} bash -c 'compile "$0" "$1"' "$out" {} || { echo "Bygget feilet"; exit 1; }
for t in "${tests[@]}"; do "${CXX:-g++}" $kontroll "$out/tests_$t.o" "$out"/unreal_*.o -o "$out/$t" -pthread || { echo "Bygget feilet"; exit 1; }; done

mkdir "$out/bilder"
jobs=("core gen" "core audio" "core input $out/bilder" "dev" "look" "forbedring" "horde" "spree" "lys" "choir" "queen" "named" "robber" "codex_souls 1 3" "codex_souls 4 6" "codex_souls 7 9" "codex_souls 10 12" "codex_lang" "codex_input" "codex_lagring" "trapp warrior 50" "trapp wizard 50" "trapp hunter 50")
for g in fiender utgang veier sjefer dorer kontroll skjerm vindu journal gear lagring helter likt kister opprydding evner echoes stair; do jobs+=("play $g"); done
for d in 0 1 2; do for h in warrior wizard hunter; do jobs+=("core bot $h $d"); done; done
# Annenhver prøve til hver del, så de tar omtrent like lang tid
mine=(); for i in "${!jobs[@]}"; do [ $((i % av)) -eq $((nr - 1)) ] && mine+=("${jobs[$i]}"); done

one() {
	name=$(echo "$2" | cut -d' ' -f1-4 | tr ' /' '__')
	# shellcheck disable=SC2086
	timeout "$frist" "$1"/$2 > "$1/$name.log" 2>&1; code=$?
	if [ $code -ne 0 ] || grep -q 'SITTER FAST' "$1/$name.log"; then echo "FEIL  $2 (kode $code)"; cat "$1/$name.log"; exit 1; fi
	echo "ok    $2"; grep '^kjent' "$1/$name.log"; exit 0
}
export -f one
printf '%s\n' "${mine[@]}" | xargs -P "$(nproc)" -I{} bash -c 'one "$0" "$1"' "$out" {} && { [ "$av" -eq 1 ] && echo "Alle testene er grønne" || echo "Del $del er grønn: ${#mine[@]} av ${#jobs[@]} prøver"; } || { echo "Noe feilet"; exit 1; }
