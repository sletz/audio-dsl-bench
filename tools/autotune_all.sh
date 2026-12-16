#!/bin/bash
# Elects the best Faust options for every kernel with fcautotool (faust of the ocpp* engines).
# TOOLCHAIN=NAME uses toolchains/NAME/ and writes the AUTOTOOL directory of toolchains/NAME.env;
# otherwise tools/faust-cert7 and results/autotool (AUTOTOOL_DIR=... with CERT_BIN=... for another build).
set -u
HERE="$(cd "$(dirname "$0")/.." && pwd)"
OUT="${AUTOTOOL_DIR:-$HERE/results/autotool}"
if [ -n "${TOOLCHAIN:-}" ]; then
  # shellcheck disable=SC1090
  . "$HERE/toolchains/$TOOLCHAIN.env"
  export FAUST_CERT_BIN="$HERE/toolchains/$TOOLCHAIN/bin/faust-cert" FAUSTLIB="$HERE/toolchains/$TOOLCHAIN/faustlibraries"
  OUT="$HERE/$AUTOTOOL"
fi
export FAUST="$HERE/tools/faust-cert.sh" FCBENCH_ARCH_FLAGS="-mcpu=native"
[ -n "${TOOLCHAIN:-}" ] && export CPATH="$HERE/toolchains/$TOOLCHAIN/include${CPATH:+:$CPATH}"
mkdir -p "$OUT"
ALL=$(sed -n 's/^KERNELS=\${KERNELS:-"\(.*\)"}$/\1/p' "$HERE/run_all.sh")
for n in ${KERNELS:-$ALL}; do
  fcautotool "$HERE/dsp/$n.dsp" > "$OUT/$n.txt" 2>&1
  echo "$n: $(grep -m1 -iE 'elected|winner|verdict' "$OUT/$n.txt")"
done
