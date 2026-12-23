#!/bin/bash
# Builds tools/faust-ref: the faust compiler of the results, master-dev 2.98.3 (or another revision
# into another name: BRANCH=7db73ba19 OUT=faust-cert7, then CERT_BIN=faust-cert7 for the ocpp engines),
# exported with git archive (the faust checkout's working tree is not touched) and built
# with the Makefile of build/ (configuring cmake by hand gave a binary that crashed).
#   FAUST_REPO=/Users/letz/faust BRANCH=e0f4770bd tools/build-faust-cert.sh
set -euo pipefail
HERE="$(cd "$(dirname "$0")/.." && pwd)"
FAUST_REPO=${FAUST_REPO:-/Users/letz/faust}
BRANCH=${BRANCH:-e0f4770bd}
OUT=${OUT:-faust-ref}
WORK=$(mktemp -d)
trap 'rm -rf "$WORK"' EXIT
git -C "$FAUST_REPO" archive "$BRANCH" | tar -x -C "$WORK"
make -C "$WORK/build" cmake BACKENDS=regular.cmake TARGETS=regular.cmake > "$WORK/cmake.log"
make -C "$WORK/build" faust > "$WORK/make.log"
cp "$WORK/build/bin/faust" "$HERE/tools/$OUT"
echo "$(git -C "$FAUST_REPO" rev-parse --short "$BRANCH") $("$HERE/tools/$OUT" --version | head -1)"
