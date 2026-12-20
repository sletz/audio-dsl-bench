#!/bin/bash
# tools/flow_check.sh NAME : builds dsp/NAME.flow and dsp/NAME.cpp strict, both at -ffp-contract=off, into
# build/flow_check/NAME/check and runs it (tools/flow_check.cpp): relative RMS of the Flow port against the C++
# port over 4 s of the harness input, and a rough timing of both. For writing a port; the bench itself
# compares every engine with Faust cpp-scal. FAST=1 compiles both with -ffast-math instead.
set -euo pipefail
HERE="$(cd "$(dirname "$0")/.." && pwd)"
N=$1
FLOWC="${FLOWC:-$HERE/tools/flowc}"
OBJCOPY=/opt/local/libexec/llvm-21/bin/llvm-objcopy
[ -x "$FLOWC" ] || { echo "flow_check: $FLOWC missing, run tools/build-flow.sh" >&2; exit 1; }
D="$HERE/build/flow_check/$N"
rm -rf "$D"; mkdir -p "$D"; cd "$D"
fl="-O3 -ffp-contract=off"; [ -n "${FAST:-}" ] && fl="-O3 -ffast-math"
cat "$HERE/dsp/$N.flow" "$HERE/tools/flow_abi.flow" > flow_port.flow
ENTRIES="dsp_new dsp_process dsp_delete dsp_num_inputs dsp_num_outputs"
if ! env -u FLOWC_BUNDLE FLOWC_TYPECHECK=1 FLOWC_CHECKS=0 FLOWC_LENIENT=0 FLOWC_LIBRARY=1 \
     FLOWC_EXPORT="$(echo $ENTRIES | tr ' ' ,)" FLOWC_IN=flow_port.flow FLOWC_OUT=flow_port.c "$FLOWC" > flow_port.log 2>&1; then
  cat flow_port.log >&2
  echo "flow_check: flowc rejected dsp/$N.flow (line numbers count from the top of the port)" >&2
  exit 1
fi
grep -i warning flow_port.log >&2 || true
clang -std=gnu11 -mcpu=native $fl -fvisibility=hidden -w -c flow_port.c -o flowc_strict.raw.o
ld -r flowc_strict.raw.o -o flowc_strict.local.o
$OBJCOPY $(for e in $ENTRIES; do printf -- '--redefine-sym _flow_export_%s=_flow_%s_strict ' $e $e; done) \
  flowc_strict.local.o flowc_strict.o
printf '#include <algorithm>\n#include <cmath>\n#include <cstdint>\n#include <cstring>\n#include "ext_dsp.h"\nnamespace cxx_strict {\n#include "%s"\n}\ndsp* make_cxx_strict() { return new cxx_dsp<cxx_strict::Dsp>(); }\nFLOW_ENGINE(strict)\n' "$HERE/dsp/$N.cpp" > engines.cpp
CXX="clang++ -std=c++17 -mcpu=native -I$HERE/tools -I/usr/local/include"
$CXX $fl -c engines.cpp -o engines.o
$CXX -O2 -c "$HERE/tools/flow_check.cpp" -o flow_check.o
$CXX -o check flow_check.o engines.o flowc_strict.o
./check
