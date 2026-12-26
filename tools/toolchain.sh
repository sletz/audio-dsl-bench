#!/bin/bash
# tools/toolchain.sh NAME : builds the compilers listed in toolchains/NAME.env into toolchains/NAME/
# (not versioned), each from a git archive of its checkout at the pinned revision (the working
# trees are not touched):
#   bin/faust-ref, bin/faust-cert   faust of the cpp-* engines, and of the ocpp* and best* engines
#   lib/libfaustwithllvm.a          libfaust with LLVM, for the llvm-* engines
#   include/faust                   the architecture headers of FAUST_REF_REV
#   faustlibraries/, sr48/          the libraries at FAUSTLIB_REV, and their copy with SR = 48000
#   bin/onda, include/              the Onda compiler and its ABI header
#   lib/libydsp_engine.a            the YDSP JIT of YUP (tools/ydsp), with YUP_PATCHES applied
#   bin/flowc                       the Flow compiler at FLOW_REV (tools/build-flow.sh); without FLOW_REV,
#                                   the toolchain has no Flow and build.sh leaves the flow engines out
#   manifest.txt                    the resolved revisions and the --version of every tool
# A part already built is kept (delete its file to rebuild it); ONLY="faust onda yup flow libs" restricts.
# Checkouts: FAUST_REPO, ONDA_REPO, YUP_REPO, FAUSTLIB_REPO, FLOW_REPO.
set -euo pipefail
HERE="$(cd "$(dirname "$0")/.." && pwd)"
NAME=${1:?usage: tools/toolchain.sh NAME (toolchains/NAME.env)}
ENV="$HERE/toolchains/$NAME.env"
[ -f "$ENV" ] || { echo "toolchain.sh: $ENV missing" >&2; exit 1; }
# shellcheck disable=SC1090
. "$ENV"
FAUST_REPO=${FAUST_REPO:-/Users/letz/faust}
ONDA_REPO=${ONDA_REPO:-/Users/letz/Developpements/onda}
YUP_REPO=${YUP_REPO:-/Users/letz/Developpements/yup}
FAUSTLIB_REPO=${FAUSTLIB_REPO:-/Users/letz/Developpements/faustlibraries}
FLOW_REPO=${FLOW_REPO:-/Users/letz/Developpements/flow}
T="$HERE/toolchains/$NAME"
ONLY=${ONLY:-"libs faust onda yup flow"}
mkdir -p "$T/bin" "$T/lib" "$T/include" "$T/src" "$T/logs"
want() { [[ " $ONLY " == *" $1 "* ]]; }
log() { echo "toolchain $NAME: $*"; }
JOBS=$(sysctl -n hw.ncpu)

# faustlibraries at FAUSTLIB_REV, and sr48/ (platform.lib with SR = 48000.0)
if want libs && [ ! -f "$T/sr48/platform.lib" ]; then
  log "faustlibraries $FAUSTLIB_REV"
  rm -rf "$T/faustlibraries" "$T/sr48"; mkdir -p "$T/faustlibraries" "$T/sr48"
  git -C "$FAUSTLIB_REPO" archive "$FAUSTLIB_REV" | tar -x -C "$T/faustlibraries"
  cp "$T"/faustlibraries/*.lib "$T/sr48/"
  sed -i '' 's|^SR = min(192000.0, max(50.0, fconstant(int fSamplingFreq, <math.h>)));|SR = 48000.0; // fixed at compile time (sr48 copy of the bench)|' "$T/sr48/platform.lib"
  grep -q '^SR = 48000.0;' "$T/sr48/platform.lib" || { echo "toolchain.sh: SR line of platform.lib not found" >&2; exit 1; }
fi

# faust: FAUST_REF_REV with the LLVM static library, FAUST_CERT_REV without (the same build when equal)
build_faust() {  # $1 = revision, $2 = with LLVM (1/0), $3 = output name
  local rev=$1 llvm=$2 out=$3 w="$T/src/faust-$1"
  log "faust $rev (llvm=$llvm) -> bin/$out"
  rm -rf "$w"; mkdir -p "$w"
  git -C "$FAUST_REPO" archive "$rev" | tar -x -C "$w"
  # the regular backends, plus LLVM in the static library; the compiler and the static library only
  cp "$w/build/backends/regular.cmake" "$w/build/backends/bench.cmake"
  cp "$w/build/targets/regular.cmake" "$w/build/targets/bench.cmake"
  cat >> "$w/build/targets/bench.cmake" <<'EOF'
set ( INCLUDE_OSC         OFF CACHE STRING  "Include Faust OSC static library" FORCE )
set ( INCLUDE_HTTP        OFF CACHE STRING  "Include Faust HTTPD static library" FORCE )
EOF
  local mk=(BACKENDS=bench.cmake TARGETS=bench.cmake)
  if [ "$llvm" = 1 ]; then
    echo 'set ( LLVM_BACKEND STATIC CACHE STRING "Include LLVM backend" FORCE )' >> "$w/build/backends/bench.cmake"
    echo 'set ( INCLUDE_STATIC ON CACHE STRING "Include static Faust library" FORCE )' >> "$w/build/targets/bench.cmake"
    mk+=(INCLUDE_LLVM=ON "LLVM_CONFIG=$FAUST_LLVM_CONFIG")
  fi
  make -C "$w/build" cmake "${mk[@]}" > "$T/logs/faust-$rev-cmake.log" 2>&1
  make -C "$w/build" faust > "$T/logs/faust-$rev-make.log" 2>&1
  cp "$w/build/bin/faust" "$T/bin/$out"
  if [ "$llvm" = 1 ]; then
    cmake --build "$w/build/faustdir" --target staticlib -j "$JOBS" > "$T/logs/faust-$rev-staticlib.log" 2>&1
    cp "$w/build/lib/libfaustwithllvm.a" "$T/lib/"
    rm -rf "$T/include/faust"; cp -R "$w/architecture/faust" "$T/include/faust"
  fi
}
if want faust; then
  [ -x "$T/bin/faust-ref" ] && [ -f "$T/lib/libfaustwithllvm.a" ] || build_faust "$FAUST_REF_REV" 1 faust-ref
  if [ ! -x "$T/bin/faust-cert" ]; then
    if [ "$(git -C "$FAUST_REPO" rev-parse "$FAUST_CERT_REV")" = "$(git -C "$FAUST_REPO" rev-parse "$FAUST_REF_REV")" ]; then
      cp "$T/bin/faust-ref" "$T/bin/faust-cert"
    else
      build_faust "$FAUST_CERT_REV" 0 faust-cert
    fi
  fi
fi

# Onda at ONDA_REV, against MacPorts LLVM 21 through the shadow prefix (see tools/build-onda.sh)
if want onda && [ ! -x "$T/bin/onda" ]; then
  log "onda $ONDA_REV"
  w="$T/src/onda"; rm -rf "$w"; mkdir -p "$w"
  git -C "$ONDA_REPO" archive "$ONDA_REV" | tar -x -C "$w"
  P=$("$HERE/tools/make-llvm-shadow.sh")
  (cd "$w" && LLVM_SYS_211_PREFIX="$P" ONDA_LLVM_LINK_MODE=static RUSTFLAGS="-L native=/opt/local/lib" \
    MACOSX_DEPLOYMENT_TARGET=26.0 cargo build -p onda_cli --release) > "$T/logs/onda.log" 2>&1
  cp "$w/target/release/onda" "$T/bin/onda"
  cp "$w/include/onda_processor_abi.h" "$T/include/"
fi

# YUP at YUP_REV plus YUP_PATCHES, and the YDSP engine library of tools/ydsp
if want yup && [ ! -f "$T/lib/libydsp_engine.a" ]; then
  log "yup $YUP_REV${YUP_PATCHES:+ + $YUP_PATCHES}"
  w="$T/src/yup"; rm -rf "$w" "$T/src/ydsp-build"; mkdir -p "$w"
  git -C "$YUP_REPO" archive "$YUP_REV" | tar -x -C "$w"
  for c in ${YUP_PATCHES:-}; do
    git -C "$YUP_REPO" format-patch -1 --stdout "$c" | patch -p1 -d "$w" > "$T/logs/yup-patch-$c.log"
  done
  cmake -S "$HERE/tools/ydsp" -B "$T/src/ydsp-build" -G Ninja -DCMAKE_BUILD_TYPE=Release -DYUP_ROOT="$w" \
    > "$T/logs/ydsp-cmake.log" 2>&1
  cmake --build "$T/src/ydsp-build" > "$T/logs/ydsp-build.log" 2>&1
  cp "$T/src/ydsp-build/libydsp_engine.a" "$T/lib/"
fi

# Flow at FLOW_REV: the self-hosted flowc, bootstrapped from the C snapshot of that commit
if want flow && [ -n "${FLOW_REV:-}" ] && [ ! -x "$T/bin/flowc" ]; then
  log "flow $FLOW_REV"
  FLOW_REPO="$FLOW_REPO" REV="$FLOW_REV" DEST="$T/bin/flowc" "$HERE/tools/build-flow.sh" > "$T/logs/flow.log" 2>&1
fi

# Cmajor is installed, not built: check that its version is the pinned one
CMAJ_HAVE=$(${CMAJ:-cmaj} version 2>/dev/null | sed -n 's/^Cmajor Version: //p')
[ "$CMAJ_HAVE" = "$CMAJ_VERSION" ] || echo "toolchain.sh: warning: cmaj $CMAJ_HAVE installed, $NAME pins $CMAJ_VERSION" >&2

ver() { [ -x "$1" ] && "$1" --version | head -1 || echo "(not built)"; }
{
  echo "toolchain $NAME (toolchains/$NAME.env)"
  echo "faust-ref   $(git -C "$FAUST_REPO" rev-parse --short=9 "$FAUST_REF_REV")  $(ver "$T/bin/faust-ref")"
  echo "faust-cert  $(git -C "$FAUST_REPO" rev-parse --short=9 "$FAUST_CERT_REV")  $(ver "$T/bin/faust-cert")"
  echo "libfaust    LLVM $("$FAUST_LLVM_CONFIG" --version)"
  echo "faustlib    $(git -C "$FAUSTLIB_REPO" rev-parse --short=9 "$FAUSTLIB_REV")"
  echo "onda        $(git -C "$ONDA_REPO" rev-parse --short=9 "$ONDA_REV^{commit}")  $(ver "$T/bin/onda")"
  echo "yup         $(git -C "$YUP_REPO" rev-parse --short=9 "$YUP_REV")${YUP_PATCHES:+  + $YUP_PATCHES}"
  if [ -n "${FLOW_REV:-}" ]; then
    echo "flow        $(git -C "$FLOW_REPO" rev-parse --short=9 "$FLOW_REV^{commit}")  $(cut -d' ' -f2 "$T/bin/flowc.version" 2>/dev/null || echo "(not built)")"
  fi
  if [ -n "${MLIR_BIN:-}" ]; then
    echo "mlir        $("$MLIR_BIN/mlir-opt" --version 2>/dev/null | sed -n 's/.*LLVM version //p' || true)"
  fi
  echo "cmaj        $CMAJ_HAVE"
  echo "fcautotool  $(command -v fcautotool) $(shasum "$(command -v fcautotool)" | cut -c1-12)"
  echo "clang       $(clang++ --version | head -1)"
} > "$T/manifest.txt"
cat "$T/manifest.txt"
