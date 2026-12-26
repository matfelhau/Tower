#!/usr/bin/env bash
# Skriver tabellen over vanskelighetsgrad. tests/balanse.sh [runder] [mappe med en annen utgave av repoet]
set -eu
here=$(cd "$(dirname "$0")" && pwd); runs=${1:-40}; cd "${2:-$here/..}"
out=$(mktemp -d); trap 'rm -rf "$out"' EXIT
"${CXX:-g++}" -std=c++17 -O2 -fno-access-control -Iunreal/Source/Tower/Core "$here/balanse.cpp" unreal/Source/Tower/Core/*.cpp -o "$out/balanse" -pthread
echo "| Dør | Helt | Ferdigheter | Seire | Etasje nådd | Hjerter mistet | Sjeler | Tid | Døde oftest av |"
echo "|---|---|---|---|---|---|---|---|---|"
for d in 1 2 3; do for s in ingen alle; do for h in warrior wizard hunter; do echo "$h $d $s $runs"; done; done; done |
	xargs -P "$(nproc)" -L1 "$out/balanse" | sort
