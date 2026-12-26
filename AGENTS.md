# AGENTS.md - audio-dsl-bench

Notes for coding agents working in this repository. The README describes the project for readers;
this file says how to change it without breaking the measurements.

## What the project is

The same DSP programs written in Faust, onda, Cmajor, YDSP, plain C++ and Flow (`dsp/NAME.*`), built by
`build.sh` into one harness (`harness.cpp`) that checks every engine's output against Faust
`cpp-scal` and then times interleaved, shuffled rounds. `run_all.sh` measures every program in two
passes and regenerates the report. Measured on an Apple M5 (macOS); `tools/linux/` runs the same
programs on x86-64 Linux.

## Rules

- **Commit and push only when asked.** Keep the history linear: rebase or squash, no merge
  commits. Commit messages follow the existing style: one short imperative English line, a body
  only when it explains something.
- **Generated files are never edited by hand.** `results/*.tsv` (`results_motion.tsv` included), `results/results.json`,
  `results/sessions/`, `results/elections/`, `report/versions/`,
  `results/bound.json`, `results/autotool/`, `report/audio-dsl-bench.html` and
  `report/languages-*.svg` come from `run_all.sh`, `report/gen.py`, `report/readme_chart.py`,
  `tools/loop_bound.py` and `tools/autotune_all.sh`. Change the template (`report/template.html`)
  or the scripts, then regenerate.
- **Numbers in prose come from the data.** The README and the report quote geometric means,
  win counts and per-program timings; after a new measurement, re-read them against
  `results/results.json` or let `gen.py` substitute them.
- **A port computes the same thing as the Faust program.** Same algorithm, default parameter
  values and 48 kHz constants; its `rel_rms` against `cpp-scal` must stay small (fast-math and
  chaotic programs such as `greyhole` diverge more, which is expected). The C++ ports are plain
  C++17 written for speed: no intrinsics, pragmas or libraries. The Flow ports follow the C++
  port, operation for operation (`tools/flow_check.sh NAME` compares them); a float literal
  inside an f32 expression is a C `double` in flowc's output, so they use typed `const`s.
- **Pinned versions.** Onda 0.9.4 (processor ABI 7, `toolchains/2026-12/bin/onda`), Faust 2.98.3
  `e0f4770bd` for every Faust engine (`tools/faust-ref`), faustlibraries `cd7555d`,
  Cmajor 1.0.3415 (its `cmaj` and `libCmajPerformer.dylib`: `CMAJ` and `CMAJ_DYLIB` when the
  installed one is another version), Flow `33d1e355` (2.0.0, `tools/flowc`). Changing one means updating `README.md` and `tools/linux/README.md`, and
  remeasuring. `results/autotool/` was elected with that Faust. The main results
  are a copy of the `cmajor-1.0.3415@2026-12-onda-pr2` run of the session `2026-12-25`. The Linux guide still
  names Cmajor 1.0.3209, with which it was written.
- **Unversioned build products.** `tools/faust-ref`, `tools/flowc` and `sr48/`
  are rebuilt by `tools/build-faust-cert.sh`, `tools/build-flow.sh` and `tools/make-sr48.sh`; `toolchains/NAME/` by
  `tools/toolchain.sh NAME`; `build/` is scratch.
- **Toolchains.** `toolchains/NAME.env` pins every compiler of a comparison (Faust revisions and
  the LLVM of libfaust, faustlibraries, Onda, YUP and its patches, Flow, Cmajor, the fcautotool
  election). `sources/NAME.env` pins, per language, the git revision of the ports; each one is
  on `main` or under a `sources/NAME` tag, and `tools/sources.sh NAME` assembles it in
  `build/sources/NAME/dsp/`. A manifest is never edited once results measured with it are
  committed: a new set of versions is a new file. Publishing new main results adds an annotated tag
  `results/DATE` on their commit and a line in `docs/versions/README.md`. Each measured session gets
  `docs/versions/SESSION.md` (index in `docs/versions/README.md`), which explains the measured
  changes by the changes of each compiler (commits, defaults, options) or of the ports.

## Measuring

- A full `./run_all.sh` takes about 30 minutes: run it in the background, on an idle machine on
  AC power. For a test run, set `RESULTS_DIR=build/some-dir` so that `results/` and the report
  are left alone; `KERNELS="sine zita_rev"` restricts the programs.
- Build output goes to `build/NAME.build.log` and is shown only when the build fails.
- Before trusting a change in timing, compare with the previous run and with earlier commits
  (`git show COMMIT:results/results.tsv`). A program slower by the same factor on every engine
  was measured while the machine was busy: re-run that program. A single engine that jumps with
  a small median absolute deviation can also be an outlier of one run; re-run it before
  concluding.
- **Comparing versions**: `SESSION=NAME RUNS="TC@SRC TC@SRC ..." ./run_all.sh` (about 35
  minutes per run) measures, for each program, the runs one after the other, writes
  `results/sessions/NAME/RUN/` and compares the first and the last run in
  `report/versions/NAME/` (`report/compare.py` for any other pair). Compare two runs that differ
  on one axis only: the toolchain (compiler effect) or the sources (port effect);
  `compare.py` labels each language `compiler`, `ports`, `control` or `mixed`. Elect `best-fm`
  for a new toolchain first: `TOOLCHAIN=B tools/autotune_all.sh` writes
  `results/elections/B/`. A compiler whose default contract
  changed (Onda 0.9.3 relaxes by default: the strict variant passes `--strict-math`) must keep
  the strict and fast-math variants comparable.
- The two passes: `results/results.tsv` uses clang's default contraction, and
  `results/results_nocontract.tsv` builds the strict C++ variants with `-ffp-contract=off` (the
  "IEEE" columns of the report). A third pass, `results/results_motion.tsv`, runs every
  engine and the `ocpp-nost` witness with the controls of `dsp/NAME.params` in motion (`BENCH_MOTION`, scenarios
  `static`, `steps`, `moving`; "Parameters in motion" in the README); `MOTION=0` skips it,
  `MOTION_ONLY=1` runs it alone, and a session runs it only with `MOTION=1`. `ocpp-nost` exists
  only in that pass, so it is in none of the engine lists below.
- `BENCH_ENGINES="cpp-,ocpp,best,llvm,flow-mlir"` times only the engines whose name starts with one of these
  prefixes (keep `cpp-` and `ocpp`, the references). Such a session lacks the other engines: it cannot become the main results.
- `flow-mlir` (the Flow ports through Flow's MLIR backend, strict only, without `fdn8`) is built when `MLIR_BIN` holds
  `mlir-opt`: by default, and in a toolchain that sets it (`flow-mlir.env`). It is in no engine list of the report or of
  `tools/linux/`. An edit of a Flow port for it must leave the machine code of the C engines unchanged.

## Where things are listed

Adding a program or an engine touches several lists that must agree:

- **Program**: the six sources in `dsp/`, `KERNELS` in `run_all.sh`, `CATS` in
  `report/gen.py` and `report/readme_chart.py`. With sliders or numerical entries, also
  `dsp/NAME.params`, which names each control in every port: the motion pass checks that every
  port follows it (relative RMS against `ocpp-nost`), and leaves out an engine that cannot set one.
- **Engine**: `harness.cpp` (`add_faust` or an `Engine` subclass), `build.sh`, the engine lists of
  `report/gen.py` (`GROUPS`, `IEEE`, `FAST`, `LABEL`, `ALL_S`, `ALL_F`, `LANG_S`, `LANG_F`),
  `report/readme_chart.py`, `LANGS` and `TOOLS` in `report/compare.py`, `ENGINES` in
  `tools/loop_bound.py`, and `tools/linux/run.py` and `tools/linux/summarize.py`. A new language
  also goes in `tools/sources.sh` (its extension) and `tools/toolchain.sh` (its compiler).
- **Harness output columns**: read by `report/gen.py` and `tools/linux/summarize.py`; change
  both with the `printf` in `harness.cpp`. Under `BENCH_MOTION` three columns follow (witness
  difference and number of moved controls), read only by the motion part of `report/gen.py`.

## Paths

`build.sh` defaults to the maintainer's checkouts (`../onda`, `../faustlibraries`, `../yup`,
MacPorts LLVM 21 in `/opt/local`, libfaust and Cmajor in `/usr/local`, `tools/flowc`). Override
them with `ONDA`, `ONDA_INCLUDE`, `FAUST_REF`, `CERT_BIN`, `FAUSTLIB`, `SR48DIR`, `LIBFAUST`,
`FAUST_INC`, `FLOWC`, `CMAJ`, `CMAJ_DYLIB` and `YUP_ROOT` rather than editing the defaults. The checkout of
faustlibraries, the installed libfaust and the installed Cmajor move with other work: before a measurement of
`results/`, check them against the pinned versions, or point `FAUSTLIB`, `SR48DIR`, `LIBFAUST`
and `FAUST_INC` at the pinned copies of a toolchain (`toolchains/faust-2.98.3/faustlibraries`,
`sr48`, `lib/libfaustwithllvm.a`, `-I.../include`). Their drift shows in the harness: the
deviations of the engines that do not read those libraries (onda, C++, Flow, the fixed-SR
builds) change against `cpp-scal`.
