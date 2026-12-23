#!/bin/bash
# tools/sources.sh NAME : assembles build/sources/NAME/dsp/, the ports of every language at the git
# revisions pinned in sources/NAME.env, and writes build/sources/NAME/manifest.txt.
# Each language owns the files of its extension anywhere under dsp/ (dsp/common/ included):
#   FAUST_SRC .dsp   ONDA_SRC .onda   CMAJ_SRC .cmajor   YDSP_SRC .ydsp   CXX_SRC .cpp   FLOW_SRC .flow
# FLOW_SRC is optional: without it the set has no Flow ports and build.sh leaves the flow engines out.
# PARAMS_SRC (.params, the controls of the motion pass and their name in each port) is optional too: without
# it that pass moves every Faust slider and times the Faust engines alone.
# A revision must stay reachable: it is on main, or a tag sources/... points to a commit that
# contains it (tag the head of a pull request before citing it). The working tree is not touched.
set -euo pipefail
HERE="$(cd "$(dirname "$0")/.." && pwd)"
NAME=${1:?usage: tools/sources.sh NAME (sources/NAME.env)}
ENV="$HERE/sources/$NAME.env"
[ -f "$ENV" ] || { echo "sources.sh: $ENV missing" >&2; exit 1; }
# shellcheck disable=SC1090
. "$ENV"
OUT="$HERE/build/sources/$NAME"
rm -rf "$OUT"; mkdir -p "$OUT/dsp"
{
  echo "sources     $NAME (sources/$NAME.env)"
  for spec in faust:FAUST_SRC:dsp onda:ONDA_SRC:onda cmaj:CMAJ_SRC:cmajor ydsp:YDSP_SRC:ydsp cxx:CXX_SRC:cpp flow:FLOW_SRC:flow params:PARAMS_SRC:params; do
    IFS=: read -r lang var ext <<< "$spec"
    [ $lang = flow ] && [ -z "${FLOW_SRC:-}" ] && continue
    [ $lang = params ] && [ -z "${PARAMS_SRC:-}" ] && continue
    rev=${!var:?sources.sh: $var missing in $ENV}
    c=$(git -C "$HERE" rev-parse --verify --quiet "$rev^{commit}") || { echo "sources.sh: $var=$rev is not a commit" >&2; exit 1; }
    if ! git -C "$HERE" merge-base --is-ancestor "$c" main 2>/dev/null && [ -z "$(git -C "$HERE" tag --list 'sources/*' --contains "$c")" ]; then
      echo "sources.sh: $var=$rev is neither on main nor under a sources/ tag: tag it (git tag sources/NAME $rev)" >&2; exit 1
    fi
    files=$(git -C "$HERE" ls-tree -r --name-only "$c" -- dsp | grep "\.$ext\$" || true)
    [ -n "$files" ] || { echo "sources.sh: no .$ext file under dsp/ at $rev" >&2; exit 1; }
    # shellcheck disable=SC2086
    git -C "$HERE" archive "$c" -- $files | tar -x -C "$OUT"
    # one hash of the language's files, so that two revisions with the same ports compare equal
    h=$(git -C "$HERE" ls-tree -r "$c" -- $files | git hash-object --stdin | cut -c1-12)
    printf 'src-%-7s %s  files %s  (%s)\n' "$lang" "$(git -C "$HERE" rev-parse --short=9 "$c")" "$h" "$rev"
  done
} > "$OUT/manifest.txt"
cat "$OUT/manifest.txt"
