#!/bin/sh
# SPDX-License-Identifier: MPL-2.0
# Builds grimey-fm1 with the fm1-base it was tested with, fetched into build/base at a fixed commit.
#   ./build.sh [--release X.Y] [--host | --web]        (FM1_BASE=/path/to/fm1-base uses that one instead)
set -eu
cd "$(dirname "$0")"
APP=$PWD
COMMIT=ef33f45cd9ed0b999e897378cb549922cf6f0176
BASE=${FM1_BASE:-$APP/build/base}
if [ -z "${FM1_BASE:-}" ]; then
    [ -d "$BASE/.git" ] || git clone -q https://github.com/tidelands/fm1-base "$BASE"
    git -C "$BASE" checkout -q "$COMMIT"
    git -C "$BASE" submodule update -q --init --recursive
    test "$(git -C "$BASE" rev-parse HEAD)" = "$COMMIT"
fi
PY=python3
[ -x "$BASE/.venv/bin/python" ] && PY=$BASE/.venv/bin/python
exec "$PY" "$BASE/tools/build.py" "$APP" "$@"
