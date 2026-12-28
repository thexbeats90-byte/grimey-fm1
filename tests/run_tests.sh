#!/bin/sh
# SPDX-License-Identifier: MPL-2.0
# Everything that can be checked without an FM-1: the engine's sound, the 27 keys, each control, 400 loops at random.
set -eu
cd "$(dirname "$0")/.."
BASE=${FM1_BASE:-$PWD/build/base}
T=$(mktemp -d)
trap 'rm -rf "$T"' EXIT
cc -O2 -I. -I"$BASE/include" tests/render.c -o "$T/render" -lm
mkdir "$T/wav"
run() { n=$1; shift; ( "$T/render" "$@" > "$T/$n.log" 2>&1 || touch "$T/$n.bad" ) & }
run render "$T/wav"; run keys keys; run knobs knobs; run a loops 0 200; run b loops 200 400
wait
cat "$T"/*.log
! ls "$T"/*.bad >/dev/null 2>&1
