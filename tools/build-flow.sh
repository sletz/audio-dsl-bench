#!/bin/bash
# Builds tools/flowc (or DEST): the self-hosted Flow compiler at a pinned commit, exported with git archive
# (the Flow checkout's working tree is not touched). The checked-in bootstrap C builds a first
# flowc with cc; `flow tool compiler/scripts/ensure_flowc.flow` then compiles the flowc of that
# commit's compiler/src when it differs from the bootstrap snapshot. The binary needs nothing
# else at run time: build.sh calls it with FLOWC_IN/FLOWC_OUT, the ports import no module.
#   FLOW_REPO=/Users/letz/Developpements/flow REV=33d1e355 tools/build-flow.sh
# DEST=path/flowc writes the binary there and its version in path/flowc.version.
set -euo pipefail
HERE="$(cd "$(dirname "$0")/.." && pwd)"
FLOW_REPO=${FLOW_REPO:-/Users/letz/Developpements/flow}
REV=${REV:-33d1e355}
DEST=${DEST:-$HERE/tools/flowc}
WORK=$(mktemp -d)
trap 'rm -rf "$WORK"' EXIT
git -C "$FLOW_REPO" archive "$REV" | tar -x -C "$WORK"
(cd "$WORK" && ./flow version > "$WORK/version.log" 2>&1)
FLOWC=$(cd "$WORK" && ./flow tool compiler/scripts/ensure_flowc.flow | tail -1)
case $FLOWC in /*) ;; *) FLOWC=$WORK/$FLOWC ;; esac
cp "$FLOWC" "$DEST"
printf '%s %s\n' "$(git -C "$FLOW_REPO" rev-parse --short=8 "$REV")" "$(cat "$WORK/VERSION")" > "$DEST.version"
cat "$DEST.version"
