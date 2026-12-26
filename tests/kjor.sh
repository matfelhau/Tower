#!/usr/bin/env bash
# Bygger spillkjernen uten Unreal og kjører alle testene samtidig. Kjøres fra hvor som helst: tests/kjor.sh
# Feiler hvis en test feiler, en helt sitter fast, eller tower.bin mangler.
# tests/kjor.sh minne kjører det samme med minnesjekk: feil som ellers bare krasjer av og til, stopper testen med en gang. Tar flere ganger så lang tid.
# tests/kjor.sh minne 1/3, 2/3 og 3/3 kjører hver sin del. Til sammen er det alle prøvene.
set -u
export kontroll="" frist=300
case "${1:-}" in
	"") ;;
	minne) kontroll="-g1 -fsanitize=address,undefined -fno-sanitize-recover=all -D_GLIBCXX_ASSERTIONS"; frist=1500;;
	*) echo "Ukjent valg: $1. Bruk tests/kjor.sh, tests/kjor.sh minne eller tests/kjor.sh minne 1/3"; exit 1;;
esac
del=${2:-1/1}
[[ "$del" =~ ^([1-9])/([1-9])$ ]] && nr=${BASH_REMATCH[1]} av=${BASH_REMATCH[2]} && [ "$nr" -le "$av" ] || { echo "Ukjent del: $del. Bruk for eksempel 1/3"; exit 1; }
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
tests=(core play dev look forbedring horde spree lys choir queen named robber codex_souls codex_lang codex_input codex_lagring codex_rom codex_vault codex_ways trapp)
printf '%s\n' "${tests[@]/%/.cpp}" | sed 's|^|tests/|' | cat - <(printf '%s\n' "${src[@]}") | xargs -P "$(nproc)" -I{} bash -c 'compile "$0" "$1"' "$out" {} || { echo "Bygget feilet"; exit 1; }
for t in "${tests[@]}"; do "${CXX:-g++}" $kontroll "$out/tests_$t.o" "$out"/unreal_*.o -o "$out/$t" -pthread || { echo "Bygget feilet"; exit 1; }; done

mkdir "$out/bilder"
# De som tar lengst står først, så ingen av dem starter sent og løper alene til slutt. Tiden til hver står i utskriften; flytt en ny eller endret prøve dit den hører hjemme
jobs=(
	"play gear" "play vindu" "play evner" "play journal" "robber" "named" "play kister" "codex_souls 4 6" "core audio" "play stair" "codex_souls 7 9"
	"codex_souls 1 3" "play veier" "forbedring" "codex_souls 10 12" "play fiender" "play helter" "play echoes" "trapp hunter 50" "trapp wizard 50"
	"codex_input" "play likt" "choir" "trapp warrior 50" "play sjefer" "core gen" "play utgang" "core bot wizard 2" "core bot warrior 2"
	"core bot hunter 2" "core bot hunter 1" "core bot warrior 1" "core bot wizard 1" "codex_lang" "play skjerm" "core input $out/bilder" "horde" "spree"
	"core bot hunter 0" "play lagring" "lys" "queen" "look" "core bot wizard 0" "play dorer" "dev" "core bot warrior 0" "codex_rom" "codex_ways" "codex_vault" "codex_lagring" "play opprydding"
	"play kontroll"
)
# Delene får prøvene fram og tilbake (1 2 3 3 2 1), så de tar omtrent like lang tid
mine=(); for i in "${!jobs[@]}"; do k=$((i % (2 * av))); [ $k -lt "$av" ] || k=$((2 * av - 1 - k)); [ $k -eq $((nr - 1)) ] && mine+=("${jobs[$i]}"); done

one() {
	name=$(echo "$2" | cut -d' ' -f1-4 | tr ' /' '__')
	# shellcheck disable=SC2086
	start=$SECONDS; timeout "$frist" "$1"/$2 > "$1/$name.log" 2>&1; code=$?
	if [ $code -ne 0 ] || grep -q 'SITTER FAST' "$1/$name.log"; then echo "FEIL  $2 (kode $code)"; cat "$1/$name.log"; exit 1; fi
	echo "ok    $2 ($((SECONDS - start)) s)"; grep '^kjent' "$1/$name.log"; exit 0
}
export -f one
printf '%s\n' "${mine[@]}" | xargs -P "$(nproc)" -I{} bash -c 'one "$0" "$1"' "$out" {} && { [ "$av" -eq 1 ] && echo "Alle testene er grønne" || echo "Del $del er grønn: ${#mine[@]} av ${#jobs[@]} prøver"; } || { echo "Noe feilet"; exit 1; }
