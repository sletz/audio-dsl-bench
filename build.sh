#!/bin/bash
# build.sh NAME : builds build/NAME/bench from dsp/NAME.dsp and dsp/NAME.onda, plus the optional
# Cmajor (dsp/NAME.cmajor), YDSP (dsp/NAME.ydsp), hand-written C++ (dsp/NAME.cpp) and Flow (dsp/NAME.flow) ports.
# TOOLCHAIN=... and SOURCES=... (below) select pinned compilers and pinned ports.
set -euo pipefail
HERE="$(cd "$(dirname "$0")" && pwd)"
# TOOLCHAIN=NAME takes every compiler from toolchains/NAME/ (built by tools/toolchain.sh NAME from the
# revisions pinned in toolchains/NAME.env) and builds into build/tc-NAME/; without it, the checkouts
# and installed tools below are used as they are.
if [ -n "${TOOLCHAIN:-}" ]; then
  T="$HERE/toolchains/$TOOLCHAIN"
  [ -f "$T/manifest.txt" ] || { echo "build.sh: toolchain $TOOLCHAIN missing, run tools/toolchain.sh $TOOLCHAIN" >&2; exit 1; }
  # shellcheck disable=SC1090
  MLIR_BIN=""; . "$HERE/toolchains/$TOOLCHAIN.env"
  ONDA="$T/bin/onda"; ONDA_INCLUDE="$T/include"; FAUSTLIB="$T/faustlibraries"; SR48DIR="$T/sr48"
  FAUST_REF="$T/bin/faust-ref"; FAUST_CERT_BIN="$T/bin/faust-cert"; LIBFAUST="$T/lib/libfaustwithllvm.a"
  FAUST_INC="-I$T/include"; YDSP_LIB="$T/lib/libydsp_engine.a"; AUTOTOOL_DIR="$HERE/$AUTOTOOL"
  FLOWC="$T/bin/flowc"  # a toolchain without Flow drops the flow engines
  BUILD="$HERE/build/tc-$TOOLCHAIN"
else
ONDA="${ONDA:-$(command -v onda || printf '%s' /Users/letz/Developpements/onda/target/release/onda)}"
if ! ONDA=$(command -v "$ONDA"); then
  echo "Set ONDA to the Onda compiler." >&2
  exit 1
fi
ONDA=$(python3 -c 'import sys; from pathlib import Path; print(Path(sys.argv[1]).resolve())' "$ONDA")
ONDA_DIR=$(dirname "$ONDA")
if [ -z "${ONDA_INCLUDE:-}" ]; then
  ONDA_INCLUDE="$ONDA_DIR/../include"
  [ -f "$ONDA_INCLUDE/onda_processor_abi.h" ] || ONDA_INCLUDE="$ONDA_DIR/../../include"
fi
if [ ! -f "$ONDA_INCLUDE/onda_processor_abi.h" ]; then
  echo "Set ONDA_INCLUDE to the directory containing the matching onda_processor_abi.h." >&2
  exit 1
fi
ONDA_INCLUDE=$(cd "$ONDA_INCLUDE" && pwd)
# the libraries, their copy with SR = 48000, libfaust with LLVM and the Faust headers: the checkout and the
# installed ones unless FAUSTLIB, SR48DIR, LIBFAUST and FAUST_INC (-I...) name others, such as the pinned
# ones of a toolchain (toolchains/NAME/faustlibraries, sr48, lib/libfaustwithllvm.a, include)
FAUSTLIB="${FAUSTLIB:-/Users/letz/Developpements/faustlibraries}"
SR48DIR="${SR48DIR:-$HERE/sr48}"
# faust of the C++ engines, 2.98.3 built by tools/build-faust-cert.sh; CERT_BIN names another binary of tools/
# for the ocpp engines. The LLVM engines come from /usr/local/lib/libfaustwithllvm.a
FAUST_REF="${FAUST_REF:-$HERE/tools/faust-ref}"
FAUST_CERT_BIN="$HERE/tools/${CERT_BIN:-faust-ref}"
LIBFAUST="${LIBFAUST:-/usr/local/lib/libfaustwithllvm.a}"
FAUST_INC="${FAUST_INC:-}"
YUP_ROOT="${YUP_ROOT:-/Users/letz/Developpements/yup}"
YDSP_LIB="$HERE/build/_ydsp/libydsp_engine.a"
# Flow compiler at a pinned commit, built by tools/build-flow.sh (not versioned)
FLOWC="${FLOWC:-$HERE/tools/flowc}"
# mlir-opt and mlir-translate for the flow-mlir engine (port install mlir-22); a toolchain names them in its
# manifest (MLIR_BIN), without them the engine is left out
MLIR_BIN="${MLIR_BIN-/opt/local/libexec/llvm-22/bin}"
AUTOTOOL_DIR="${AUTOTOOL_DIR:-$HERE/results/autotool}"
BUILD="$HERE/build"
# generated prerequisites (not versioned)
[ -x "$FAUST_CERT_BIN" ] || { echo "build.sh: $FAUST_CERT_BIN missing, run tools/build-faust-cert.sh" >&2; exit 1; }
[ -x "$FAUST_REF" ] || { echo "build.sh: $FAUST_REF missing, run tools/build-faust-cert.sh" >&2; exit 1; }
[ "$SR48DIR" != "$HERE/sr48" ] || [ -f "$HERE/sr48/platform.lib" ] || "$HERE/tools/make-sr48.sh"
fi
# SOURCES=NAME takes the ports from build/sources/NAME/dsp/, assembled by tools/sources.sh NAME from
# the git revisions of sources/NAME.env (one per language); without it, from dsp/ as it is
DSP="$HERE/dsp"
if [ -n "${SOURCES:-}" ]; then
  [ -f "$HERE/build/sources/$SOURCES/manifest.txt" ] || "$HERE/tools/sources.sh" "$SOURCES" > /dev/null
  DSP="$HERE/build/sources/$SOURCES/dsp"
  if [ -n "${TOOLCHAIN:-}" ]; then BUILD="$BUILD@$SOURCES"; else BUILD="$HERE/build/src-$SOURCES"; fi
fi
# read by tools/faust-cert.sh and tools/faust-cert-sr48.sh
export FAUST_CERT_BIN FAUSTLIB SR48DIR
OBJCOPY=/opt/local/libexec/llvm-21/bin/llvm-objcopy
# Cmajor: the installed cmaj and its JIT library unless CMAJ and CMAJ_DYLIB name others, such as a build
# of the pinned version (build/tools/command/cmaj and build/tools/CmajDLL/libCmajPerformer.dylib)
CMAJ="${CMAJ:-cmaj}"
CMAJ_DYLIB="${CMAJ_DYLIB:-/usr/local/lib/libCmajPerformer.dylib}"
N=$1
# program-independent engines, built once: the YDSP JIT library (YUP, CMake) and the Cmajor JIT wrapper
# (SKIP_COMMON=1 when several builds run at once and these are already built)
if [ -z "${SKIP_COMMON:-}" ]; then
if [ -z "${TOOLCHAIN:-}" ]; then
if [ ! -f "$HERE/build/_ydsp/build.ninja" ]; then
  cmake -S "$HERE/tools/ydsp" -B "$HERE/build/_ydsp" -G Ninja -DCMAKE_BUILD_TYPE=Release -DYUP_ROOT="$YUP_ROOT" > /dev/null
fi
cmake --build "$HERE/build/_ydsp" > /dev/null
fi
mkdir -p "$HERE/build/_common"
# the library is compiled into the wrapper: it is rebuilt when CMAJ_DYLIB changes
if [ ! -f "$HERE/build/_common/cmaj_jit.o" ] || [ "$HERE/tools/cmaj_jit.cpp" -nt "$HERE/build/_common/cmaj_jit.o" ] ||
   [ "$(cat "$HERE/build/_common/cmaj_jit.dylib" 2>/dev/null)" != "$CMAJ_DYLIB" ]; then
  clang++ -std=c++17 -O2 -mcpu=native -I/usr/local/include -DCMAJ_DYLIB="\"$CMAJ_DYLIB\"" \
    -c "$HERE/tools/cmaj_jit.cpp" -o "$HERE/build/_common/cmaj_jit.o"
  printf '%s\n' "$CMAJ_DYLIB" > "$HERE/build/_common/cmaj_jit.dylib"
fi
fi
D="$BUILD/$N"
rm -rf "$D"; mkdir -p "$D"; cd "$D"
CXX="clang++ -std=c++17 -mcpu=native $FAUST_INC"

# since Onda 0.9.3 the default math mode relaxes reassociation, contraction and signed zeros: the strict
# variant asks for --strict-math when the compiler has it (0.9.2 is strict by default)
ONDA_STRICT=""
"$ONDA" --help 2>&1 | grep -q -- --strict-math && ONDA_STRICT="--strict-math"
for v in strict fast; do
  fm="$ONDA_STRICT"; [ "$v" = fast ] && fm="--fast-math"
  "$ONDA" compile "$DSP/$N.onda" --emit obj --target-cpu host -b 256 --sr 48000 $fm \
    -o onda_$v.raw.o --meta-out onda_$v.json > /dev/null
  $OBJCOPY --redefine-sym _onda_processor_init=_onda_init_$v --redefine-sym _onda_process=_onda_process_$v \
    onda_$v.raw.o onda_$v.o
done

python3 - onda_strict.json onda_fast.json > onda_meta.h <<'EOF'
import json, sys
d, fast = (json.load(open(path)) for path in sys.argv[1:])
for obj in (d, fast):
    if obj["abi_version"] != 7 or obj["metadata"]["buffers"]:
        sys.exit("expected Onda ABI 7 with no external buffers")
if d["runtime"] != fast["runtime"] or any(
    d["metadata"][key] != fast["metadata"][key] for key in ("params", "inputs", "outputs")
):
    sys.exit("Onda strict and fast objects have incompatible layouts or parameter defaults")
rt = d["runtime"]; md = d["metadata"]
print("#pragma once\n#include <cstring>")
print(f"#define ONDA_STATE_SIZE {rt['state_size_bytes']}")
print(f"#define ONDA_STATE_ALIGN {max(16, rt['state_align_bytes'])}")
print(f"#define ONDA_PARAM_SIZE {rt['param_size_bytes']}")
print(f"#define ONDA_PARAM_ALIGN {rt['param_align_bytes']}")
for direction in ("input", "output"):
    count = 0
    for port in md[f"{direction}s"]:
        if port["scalar"] != "f32" or port["slot_offset"] != count:
            sys.exit(f"expected contiguous f32 {direction} ports")
        count += port["array_len"]
    print(f"static constexpr int {direction}_count = {count};")
print("static inline void onda_write_defaults(unsigned char* p) {")
for prm in md["params"]:
    sc = prm["scalar"]; off = prm["byte_offset"]
    for i, r in enumerate(prm["default_reprs"] or []):
        o = off + i * prm["element_size_bytes"]
        ctype = {"f32": "float", "f64": "double", "i32": "int", "i64": "long long", "bool": "unsigned char"}[sc]
        val = {"true": "1", "false": "0"}.get(r, r)
        print(f"  {{ {ctype} v = ({ctype})({val}); memcpy(p + {o}, &v, sizeof v); }}")
print("}")
EOF
# the controls of the parameter-motion pass (dsp/NAME.params, none when it is missing) in the Onda parameter block
PARAMS="$DSP/$N.params"
python3 "$HERE/tools/params_code.py" "$PARAMS" onda onda_strict.json >> onda_meta.h

for mode in scal vec; do
  opt="-scal"; [ $mode = vec ] && opt="-vec -vs 32"
  for v in strict fast; do
    cls="Faust_${mode}_${v}"
    "$FAUST_REF" -I $FAUSTLIB "$DSP/$N.dsp" -lang cpp $opt -cn $cls -o $cls.h
    cat > $cls.cpp <<EOF
#include <faust/dsp/dsp.h>
#include <faust/gui/UI.h>
#include <faust/gui/meta.h>
#include <cmath>
#include <algorithm>
#include <new>
#include "$cls.h"
void* bench_place(size_t size);  // harness.cpp: the same address modulo 16 KB in every run
dsp* make_faust_${mode}_${v}() { return new (bench_place(sizeof($cls))) $cls(); }
EOF
    fl="-O3 ${STRICT_EXTRA:-}"; [ $v = fast ] && fl="-O3 -ffast-math"
    $CXX $fl -c $cls.cpp -o $cls.o
  done
done

# Faust -vec with clang mapping libm calls to Accelerate's vector functions (vsinf, vtanhf, ...)
cls=Faust_vecacc_fast
"$FAUST_REF" -I $FAUSTLIB "$DSP/$N.dsp" -lang cpp -vec -vs 32 -cn $cls -o $cls.h
sed -e 's/Faust_vec_fast/Faust_vecacc_fast/g' -e 's/make_faust_vec_fast/make_faust_vecacc_fast/' Faust_vec_fast.cpp > $cls.cpp
$CXX -O3 -ffast-math -fveclib=Accelerate -c $cls.cpp -o $cls.o

# faust -lang ocpp, and the options elected by fcautotool
FAUST_CERT="$HERE/tools/faust-cert.sh"
BEST=""
[ -f "$AUTOTOOL_DIR/$N.txt" ] && BEST=$(sed -n 's/^fcautotool: winner .* -- \(.*\)  \[.*$/\1/p' "$AUTOTOOL_DIR/$N.txt" | head -1)
[ -n "$BEST" ] || BEST="-lang ocpp"
echo "$BEST" > best_options.txt
gen_cert() {  # $1 = class, $2 = make function, $3 = c++ flags, rest = faust options ($FC = faust wrapper)
  local cls=$1 mk=$2 fl=$3; shift 3
  if "${FC:-$FAUST_CERT}" "$DSP/$N.dsp" "$@" -cn $cls -o $cls.h 2> $cls.err; then
    printf '#include <faust/dsp/dsp.h>\n#include <faust/gui/UI.h>\n#include <faust/gui/meta.h>\n#include <cmath>\n#include <algorithm>\n#include <new>\n#include "%s.h"\nvoid* bench_place(size_t size);\ndsp* %s() { return new (bench_place(sizeof(%s))) %s(); }\n' $cls $mk $cls $cls > $cls.cpp
  else  # this faust rejects the program: the engine is left out of the run
    echo "build.sh: $cls: $(head -1 $cls.err | cut -c1-120)" >&2
    printf '#include <faust/dsp/dsp.h>\ndsp* %s() { return nullptr; }\n' $mk > $cls.cpp
  fi
  $CXX $fl -c $cls.cpp -o $cls.o
}
gen_cert Faust_ocpp_strict make_faust_ocpp_strict "-O3 ${STRICT_EXTRA:-}" -lang ocpp
gen_cert Faust_ocpp_fast make_faust_ocpp_fast "-O3 -ffast-math" -lang ocpp
# ocpp without the settled regime and the call memo: the witness of the parameter-motion passes (BENCH_MOTION);
# NOST_OPTS="-nost" or "-nomc" switches off only one of them
gen_cert Faust_ocpp_nost_strict make_faust_ocpp_nost_strict "-O3 ${STRICT_EXTRA:-}" -lang ocpp ${NOST_OPTS:--nost -nomc}
gen_cert Faust_ocpp_nost_fast make_faust_ocpp_nost_fast "-O3 -ffast-math" -lang ocpp ${NOST_OPTS:--nost -nomc}
gen_cert Faust_best_fast make_faust_best_fast "-O3 -ffast-math -fbracket-depth=1024" $BEST
FC="$HERE/tools/faust-cert-sr48.sh" gen_cert Faust_ocpp48_strict make_faust_ocpp48_strict "-O3 ${STRICT_EXTRA:-}" -lang ocpp
FC="$HERE/tools/faust-cert-sr48.sh" gen_cert Faust_best48_fast make_faust_best48_fast "-O3 -ffast-math -fbracket-depth=1024" $BEST

# Cmajor: the C++ class generated by cmaj (renamed per variant, like faust -cn) and the source for its JIT
CMAJ_SRC=""; YDSP_SRC=""
[ -f "$DSP/$N.ydsp" ] && YDSP_SRC="$DSP/$N.ydsp"
if [ -f "$DSP/$N.cmajor" ]; then
  CMAJ_SRC="$DSP/$N.cmajor"
  cp "$CMAJ_SRC" cmaj_src.cmajor
  printf '{ "CmajorVersion": 1, "ID": "bench.%s", "version": "1.0", "name": "%s", "source": "cmaj_src.cmajor" }\n' $N $N > cmaj.cmajorpatch
  if "$CMAJ" generate --target=cpp --maxFramesPerBlock=256 --output=cmaj_gen.h cmaj.cmajorpatch > cmaj_gen.log 2>&1; then
    P=$(sed -n 's/^struct \([A-Za-z_0-9]*\)$/\1/p' cmaj_gen.h | head -1)
  else  # cmaj rejects the port: the cmaj-cpp engines are left out (cmaj-jit fails at run time the same way)
    echo "build.sh: cmaj generate: $(grep -m1 error: cmaj_gen.log | cut -c1-160)" >&2
    CMAJ_SRC=""
  fi
fi
for v in strict fast; do
  if [ -f cmaj_gen.h ] && [ -n "$CMAJ_SRC" ]; then
    perl -pe "s/\b$P\b/Cmaj_$v/g" cmaj_gen.h > Cmaj_$v.h
    printf '#include "ext_dsp.h"\n#include "Cmaj_%s.h"\ndsp* make_cmaj_cpp_%s() { return new cmaj_cpp_dsp<Cmaj_%s>(); }\n' $v $v $v > Cmaj_$v.cpp
  else
    printf '#include <faust/dsp/dsp.h>\ndsp* make_cmaj_cpp_%s() { return nullptr; }\n' $v > Cmaj_$v.cpp
  fi
  fl="-O3 ${STRICT_EXTRA:-}"; [ $v = fast ] && fl="-O3 -ffast-math"
  $CXX $fl -I"$HERE/tools" -c Cmaj_$v.cpp -o Cmaj_$v.o
done

# hand-written C++ port (dsp/NAME.cpp), compiled strict (IEEE pass: -ffp-contract=off) and with -ffast-math
for v in strict fast; do
  if [ -f "$DSP/$N.cpp" ]; then
    { printf '#include <algorithm>\n#include <cmath>\n#include <cstdint>\n#include <cstring>\n#include "ext_dsp.h"\nnamespace cxx_%s {\n#include "%s"\n}\n' $v "$DSP/$N.cpp"
      python3 "$HERE/tools/params_code.py" "$PARAMS" cxx cxx_$v
      printf 'dsp* make_cxx_%s() { return new cxx_dsp<cxx_%s::Dsp>(cxx_%s_set, cxx_%s_commit, cxx_%s_nparams); }\n' $v $v $v $v $v
    } > Cxx_$v.cpp
  else
    printf '#include <faust/dsp/dsp.h>\ndsp* make_cxx_%s() { return nullptr; }\n' $v > Cxx_$v.cpp
  fi
  fl="-O3 ${STRICT_EXTRA:-}"; [ $v = fast ] && fl="-O3 -ffast-math"
  $CXX $fl -I"$HERE/tools" -c Cxx_$v.cpp -o Cxx_$v.o
done

# Flow port (dsp/NAME.flow, then tools/flow_abi.flow): flowc writes C in library mode (no runtime checks), compiled
# strict (IEEE pass: -ffp-contract=off) and with -ffast-math. The C keeps the plain names of the Flow functions:
# ld -r makes every hidden symbol local, then llvm-objcopy renames the five exported entry points per variant.
FLOW_ENTRIES="dsp_new dsp_process dsp_delete dsp_num_inputs dsp_num_outputs dsp_set_param dsp_commit dsp_num_params"
FLOW_OBJS=""
FLOW_OK=""
if [ -f "$DSP/$N.flow" ]; then
  if [ ! -x "$FLOWC" ]; then
    echo "build.sh: $FLOWC missing, run tools/build-flow.sh" >&2
  else
    { cat "$DSP/$N.flow" "$HERE/tools/flow_abi.flow"; python3 "$HERE/tools/params_code.py" "$PARAMS" flow; } > flow_port.flow
    if env -u FLOWC_BUNDLE FLOWC_TYPECHECK=1 FLOWC_CHECKS=0 FLOWC_LENIENT=0 FLOWC_LIBRARY=1 \
         FLOWC_EXPORT="$(echo $FLOW_ENTRIES | tr ' ' ,)" FLOWC_IN=flow_port.flow FLOWC_OUT=flow_port.c \
         "$FLOWC" > flow_port.log 2>&1; then
      FLOW_OK=1
    else  # flowc rejects the port: the flow engines are left out
      echo "build.sh: flowc: $(grep -m1 -i error flow_port.log | cut -c1-160)" >&2
    fi
  fi
fi
for v in strict fast; do
  if [ -n "$FLOW_OK" ]; then
    fl="-O3 ${STRICT_EXTRA:-}"; [ $v = fast ] && fl="-O3 -ffast-math"
    clang -std=gnu11 -mcpu=native $fl -fvisibility=hidden -w -c flow_port.c -o flowc_$v.raw.o
    ld -r flowc_$v.raw.o -o flowc_$v.local.o
    $OBJCOPY $(for e in $FLOW_ENTRIES; do printf -- '--redefine-sym _flow_export_%s=_flow_%s_%s ' $e $e $v; done) \
      flowc_$v.local.o flowc_$v.o
    FLOW_OBJS="$FLOW_OBJS flowc_$v.o"
    printf '#include "ext_dsp.h"\nFLOW_ENGINE(%s)\n' $v > Flow_$v.cpp
  else
    printf '#include <faust/dsp/dsp.h>\ndsp* make_flow_%s() { return nullptr; }\n' $v > Flow_$v.cpp
  fi
  $CXX -O2 -I"$HERE/tools" -c Flow_$v.cpp -o Flow_$v.o
done

# The same port through Flow's MLIR backend: flowc writes MLIR, lowered with the passes of `flow mlir-lower`
# (tools/flow_cli/mlir_tools.flow of the Flow checkout), then compiled by the clang of the C engines, with the flags
# of the strict variant. The backend has no fast-math, so there is no -fm engine. One attribute that LLVM 22 writes
# on intrinsic declarations is removed: clang 21 cannot parse it.
# It also rebuilds a constant table on the stack at each access, freed only when the function returns: the 64 accesses
# per sample of fdn8 take 8.4 MB for a block of 256 samples, more than the stack, so fdn8 is left out.
FLOW_MLIR_OK=""
if [ -n "$FLOW_OK" ] && [ "$N" != fdn8 ] && [ -x "$MLIR_BIN/mlir-opt" ] && [ -x "$MLIR_BIN/mlir-translate" ]; then
  if env -u FLOWC_BUNDLE FLOWC_TYPECHECK=1 FLOWC_CHECKS=0 FLOWC_LENIENT=0 FLOWC_LIBRARY=1 FLOWC_EMIT=mlir \
       FLOWC_IN=flow_port.flow FLOWC_OUT=flow_port.mlir "$FLOWC" > flow_mlir.log 2>&1 &&
     "$MLIR_BIN/mlir-opt" --convert-linalg-to-loops --convert-vector-to-scf --convert-math-to-llvm --convert-scf-to-cf \
       --memref-expand --convert-vector-to-llvm --convert-arith-to-llvm --convert-index-to-llvm --convert-cf-to-llvm \
       --convert-func-to-llvm --finalize-memref-to-llvm --reconcile-unrealized-casts flow_port.mlir \
       -o flow_port.lowered.mlir >> flow_mlir.log 2>&1 &&
     "$MLIR_BIN/mlir-translate" --mlir-to-llvmir flow_port.lowered.mlir -o flow_port.raw.ll >> flow_mlir.log 2>&1; then
    FLOW_MLIR_OK=1
  else
    echo "build.sh: flow mlir: $(grep -m1 -i -E 'error|unsupported' flow_mlir.log | cut -c1-160)" >&2
  fi
fi
if [ -n "$FLOW_MLIR_OK" ]; then
  sed '/^attributes /s/ nocreateundeforpoison//' flow_port.raw.ll > flow_port.ll
  # flowc writes a * b + c as llvm.fmuladd, which clang fuses even with -ffp-contract=off: the IEEE pass splits it
  case "${STRICT_EXTRA:-}" in *-ffp-contract=off*)
    perl -i -pe 's/^(\s*)%(\w+) = (?:tail )?call (float|double) \@llvm\.fmuladd\.f\d+\(\w+ ([^,]+), \w+ ([^,]+), \w+ ([^)]+)\).*/$1%mul.$2 = fmul $3 $4, $5\n$1%$2 = fadd $3 %mul.$2, $6/' flow_port.ll
    if grep -q 'call.*@llvm.fmuladd' flow_port.ll; then echo "build.sh: flow mlir: fmuladd left in the IEEE pass" >&2; exit 1; fi ;;
  esac
  clang -mcpu=native -O3 ${STRICT_EXTRA:-} -w -c flow_port.ll -o flowc_mlir.raw.o
  $OBJCOPY $(for e in $FLOW_ENTRIES; do printf -- '--keep-global-symbol=_%s ' $e; done) flowc_mlir.raw.o flowc_mlir.local.o
  $OBJCOPY $(for e in $FLOW_ENTRIES; do printf -- '--redefine-sym _%s=_flow_%s_mlir ' $e $e; done) flowc_mlir.local.o flowc_mlir.o
  FLOW_OBJS="$FLOW_OBJS flowc_mlir.o"
  printf '#include "ext_dsp.h"\nFLOW_ENGINE(mlir)\n' > Flow_mlir.cpp
else
  printf '#include <faust/dsp/dsp.h>\ndsp* make_flow_mlir() { return nullptr; }\n' > Flow_mlir.cpp
fi
$CXX -O2 -I"$HERE/tools" -c Flow_mlir.cpp -o Flow_mlir.o

$CXX -O2 -I. -I"$HERE/tools" -I"$HERE/tools/ydsp" -I"$ONDA_INCLUDE" -I/usr/local/include -DCMAJ_SRC=\"$CMAJ_SRC\" -DYDSP_SRC=\"$YDSP_SRC\" -DFAUSTLIB=\"$FAUSTLIB\" -DSR48DIR=\"$SR48DIR\" -c "$HERE/harness.cpp" -o harness.o
$CXX -o bench harness.o Faust_*.o Cmaj_*.o Cxx_*.o Flow_*.o $FLOW_OBJS onda_strict.o onda_fast.o "$HERE/build/_common/cmaj_jit.o" \
  "$YDSP_LIB" "$LIBFAUST" \
  -L/opt/local/lib -lz -lzstd -lxml2 -lncurses -framework Accelerate \
  -framework Foundation -framework Cocoa -framework IOKit -framework Security -framework CoreAudio \
  -framework CoreMIDI -framework AudioToolbox -framework UserNotifications
echo "built $D/bench"
