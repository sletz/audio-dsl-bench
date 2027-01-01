#!/bin/bash
# Builds and runs every program in two passes, then regenerates the report.
#   pass 1: default clang contract (results/results.tsv)
#   pass 2: C++ strict variants at -ffp-contract=off (results/results_nocontract.tsv, the "IEEE" columns)
#   pass 3: parameters in motion (results/results_motion.tsv), every engine plus ocpp-nost, the controls of
#           dsp/NAME.params moved (every Faust slider and the Faust engines alone for a set of pinned ports
#           without it), built as pass 2, under the static, steps and moving scenarios of harness.cpp
#           (BENCH_MOTION); each line is
#           the scenario followed by the harness's columns. MOTION=0 skips it; MOTION_ONLY=1 runs it alone (a session runs it only with MOTION=1).
#   ROUNDS=21 KERNELS="sine zita_rev" ./run_all.sh
# RUNS="TOOLCHAIN@SOURCES ..." measures pinned runs instead: the compilers of toolchains/TOOLCHAIN.env
# (built by tools/toolchain.sh) on the ports of sources/SOURCES.env (assembled by tools/sources.sh;
# without @SOURCES, dsp/ as it is). For each program the runs follow one another, so that they share
# the state of the machine. A measurement session SESSION=NAME (default: the date) writes
# results/sessions/NAME/RUN/ with a manifest of both, of the bench and of the machine; report/compare.py then compares the first and
# the last run into report/versions/NAME/. Compare only runs of one session.
#   compiler effect: SESSION=compilers-2026-12 RUNS="2026-11@2026-11 2026-12@2026-11"   (same ports)
#   port effect:     SESSION=onda-pr2 RUNS="2026-12@2026-11 2026-12@onda-pr2"           (same compilers)
# TOOLCHAINS="A B" is RUNS="A B". The fcautotool election of a toolchain (results/elections/NAME/) is
# made separately by TOOLCHAIN=NAME tools/autotune_all.sh.
# BENCH_ENGINES="cpp-,ocpp,best,llvm,flow-mlir" times only the engines whose name starts with one of these prefixes
# (harness.cpp), for a session on a few engines: its results lack the others and cannot feed the report.
set -euo pipefail
HERE="$(cd "$(dirname "$0")" && pwd)"; cd "$HERE"
KERNELS=${KERNELS:-"sine fm_pad additive64 noise tanh_drive biquad8 peq10 svf_mod fir32c fir32 hoa_decoder_x hoa_decoder mixer16_x mixer16 freeverb fdn8 diffuser32 zita_rev clarinet violin frenchbell frenchbell_x crybaby moog_vcf compressor distortion phaser flanger pitch_shifter dattorro karplus bubble virtual_analog diode_ladder filter_bank noise_gate exciter autopan greyhole tapiir hoa_octo flute saw_blep supersaw wavetable dx_stack6 pink_noise velvet_noise sync_saw pwm_blamp kick808 hihat6 poly8 formant5 lorenz cubic_os2 limiter expander deesser multiband3 transient_shaper agc_rms tube_stage wavefolder bitcrusher diode_newton tape_hysteresis lattice8 oberheim korg35 ladder_zdf tonestack elliptic6 crossover3 fir256 allpass64 hum_notch8 geq31 chorus3 freq_shifter vocoder16 leslie vibrato_lagrange granular8 ring_mod foa_rotate tape_echo pingpong early24 jcrev spring fdn16 conv1k modal32 mesh8 stiff_string vocal_tract marimba lufs sdft32 autocorr64 lms32 gru8 tcn8"}
ROUNDS=${ROUNDS:-21}
RUNS=${RUNS:-${TOOLCHAINS:-}}
tc_of() { printf '%s' "${1%%@*}"; }
src_of() { case $1 in *@*) printf '%s' "${1#*@}";; esac; }
# the bench itself (harness, build, tools), which changes the times as a compiler does: its commit, and one hash
# of the files as they are, so that two commits with the same bench compare equal
bench_line() {
  local p="harness.cpp build.sh run_all.sh tools"
  # shellcheck disable=SC2086
  printf 'bench       %s  files %s%s\n' "$(git rev-parse --short=9 HEAD)" \
    "$(git ls-files -- $p ':!tools/linux' | while read -r f; do shasum "$f"; done | shasum | cut -c1-12)" \
    "$(git diff --quiet HEAD -- $p ':!tools/linux' || echo ', modified')"
}
machine_line() {
  printf 'machine     %s, %s, macOS %s (%s)\n' "$(sysctl -n machdep.cpu.brand_string)" "$(sysctl -n hw.model)" \
    "$(sw_vers -productVersion)" "$(sw_vers -buildVersion)"
}
if [ -n "$RUNS" ]; then
  SESSION=${SESSION:-$(date +%Y-%m-%d)}
  RD=${RESULTS_DIR:-results/sessions/$SESSION}
  for r in $RUNS; do
    tc=$(tc_of "$r"); src=$(src_of "$r")
    [ -f "toolchains/$tc/manifest.txt" ] || { echo "run_all.sh: run tools/toolchain.sh $tc first" >&2; exit 1; }
    mkdir -p "$RD/$r"
    cp "toolchains/$tc/manifest.txt" "$RD/$r/manifest.txt"
    if [ -n "$src" ]; then
      tools/sources.sh "$src" >> "$RD/$r/manifest.txt"
    else
      printf 'sources     dsp/ of the working tree at %s%s\n' "$(git rev-parse --short=9 HEAD)" \
        "$(git diff --quiet HEAD -- dsp || echo ', modified')" >> "$RD/$r/manifest.txt"
    fi
    { bench_line; machine_line; } >> "$RD/$r/manifest.txt"
    [ -z "${BENCH_ENGINES:-}" ] || printf 'engines     %s\n' "$BENCH_ENGINES" >> "$RD/$r/manifest.txt"
  done
else
  RD=${RESULTS_DIR:-results}   # another directory (e.g. a run with another faust build, CERT_BIN=...) skips the report
fi
mkdir -p "$RD" build
run_one() {  # $1 = program, $2 = run ("" for none), $3 = output file, $4 = extra flags for the strict C++ variants
  local n=$1 r=$2 tc="" src="" bd=build dsp=$HERE/dsp log=build/$1.build.log
  if [ -n "$r" ]; then
    tc=$(tc_of "$r"); src=$(src_of "$r"); bd=build/tc-$tc${src:+@$src}; log=build/tc-$r.$n.build.log
    [ -n "$src" ] && dsp=$HERE/build/sources/$src/dsp
  fi
  # the build log is shown only when the build fails (libfaustwithllvm.a gives hundreds of ld warnings)
  TOOLCHAIN="$tc" SOURCES="$src" STRICT_EXTRA="$4" ./build.sh "$n" > "$log" 2>&1 || { cat "$log" >&2; exit 1; }
  if [ -n "${5:-}" ]; then  # the scenarios of the motion pass, one after the other on the same build
    for m in $5; do
      (cd "$bd/$n" && BENCH_MOTION=$m ./bench "$dsp/$n.dsp" "$n" "$ROUNDS") | sed "s/^/$m	/" | tee -a "$3"
    done
  else
    (cd "$bd/$n" && ./bench "$dsp/$n.dsp" "$n" "$ROUNDS") | tee -a "$3"
  fi
}
run_pass() {  # $1 = output file name, $2 = extra flags for the strict C++ variants, $3 = motion scenarios
  if [ -n "$RUNS" ]; then
    for r in $RUNS; do : > "$RD/$r/$1"; done
    for n in $KERNELS; do
      for r in $RUNS; do run_one "$n" "$r" "$RD/$r/$1" "$2" "${3:-}"; done
    done
  else
    : > "$RD/$1"
    for n in $KERNELS; do run_one "$n" "" "$RD/$1" "$2" "${3:-}"; done
  fi
}
if [ "${MOTION_ONLY:-0}" != 1 ]; then
  run_pass results.tsv ""
  run_pass results_nocontract.tsv "-ffp-contract=off"
fi
# sessions (RUNS) compare the main passes: their motion pass only with MOTION=1
[ "${MOTION:-$([ -n "$RUNS" ] && echo 0 || echo 1)}" = 0 ] || run_pass results_motion.tsv "-ffp-contract=off" "static steps moving"
if [ -n "$RUNS" ]; then
  set -- $RUNS
  [ $# -ge 2 ] && python3 report/compare.py "$HERE" "$1" "${@: -1}" --results "$RD" --out "report/versions/$SESSION"
  exit 0
fi
[ "$RD" = results ] || { echo "results in $RD"; exit 0; }
python3 report/gen.py "$HERE"
python3 report/readme_chart.py "$HERE"
echo "report: $HERE/report/audio-dsl-bench.html"
