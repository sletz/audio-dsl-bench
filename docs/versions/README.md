# Comparing versions: compilers and ports

The bench measures two things that change independently:

- **the compilers**: Faust, Onda, YDSP (YUP), Cmajor, and clang for all the C++;
- **the ports**: the code of the DSP programs in each language (`dsp/*.dsp`, `*.onda`,
  `*.cmajor`, `*.ydsp`, `*.cpp`).

A gain can come from either. A compiler that improves speeds up the same source code; a
rewritten port speeds up the program with the same compiler. To know whether a compiler
improves, its two versions must therefore be measured **on the same ports**.

## The two axes

A measurement is a **run** `TOOLCHAIN@SOURCES`:

| | versioned file | contents | built by |
| --- | --- | --- | --- |
| toolchain | `toolchains/NAME.env` | revision of each compiler, LLVM of libfaust, faustlibraries | `tools/toolchain.sh NAME` → `toolchains/NAME/` |
| sources | `sources/NAME.env` | git revision of the ports of each language | `tools/sources.sh NAME` → `build/sources/NAME/dsp/` |

Every revision named in `sources/` is on `main` or under a `sources/...` tag (the tag keeps
the commit of a pull request reachable, even if it is squashed or abandoned). A manifest is no
longer edited once results measured with it are committed: a new state is a new file.

Two runs are compared along one axis at a time:

- **compiler effect**: same sources, different toolchains
  (`2026-11@2026-11` against `2026-12@2026-11`);
- **port effect**: same toolchain, different sources
  (`2026-12@2026-11` against `2026-12@onda-pr2`).

`report/compare.py` reads both manifests and states, for each language, what its reports
measure: `compiler`, `ports`, `control` (nothing changed: the measurement noise) or `mixed`
(compiler and ports changed together: the report says nothing about either).

## What a manifest records

Each run keeps a `manifest.txt`: the resolved revision and version of every compiler, the ports, and
since 23 December 2026 two more lines. `bench` gives the commit of the bench and one hash of its
files (`harness.cpp`, `build.sh`, `run_all.sh`, `tools/`), marked `modified` when they are not those of
the commit; `machine` gives the chip, the model and the version of macOS. The bench counts as much
as a compiler: the times of the Cmajor JIT changed by a factor of 2 or more on some programs when the harness
began to ask for its parameter endpoints. `report/compare.py` calls `mixed` a pair of runs whose bench
or machine differ.

## Published points

An annotated tag `results/DATE` marks each commit whose main results are published: it holds together
the results, the report, the ports, the bench and the manifests of the compilers.

| tag | commit | compilers | ports | session |
| --- | --- | --- | --- | --- |
| `results/2026-12-23` | `dd8461c` | `toolchains/faust-2.98.3.env` | `sources/2026-12.env` | `faust-2.98.3` |
| `results/2026-12-26` | the tagged commit | `toolchains/cmajor-1.0.3415.env` | `sources/2026-12-onda-pr2.env` | `2026-12-25` |

```bash
git show results/2026-12-23                 # what was measured, and with what
# the same measurement again, with the bench and the ports of that commit
git worktree add ../bench-dec23 results/2026-12-23 && cd ../bench-dec23
tools/toolchain.sh faust-2.98.3
SESSION=again RUNS=faust-2.98.3 MOTION=1 ./run_all.sh
```

`sources/2026-12.env` was added just after that commit, to name its ports: `RUNS="faust-2.98.3@2026-12
NEW@2026-12"` compares later compilers on them.

## Sessions

A **session** is one call of `run_all.sh` that measures several runs, alternating them
program by program so that they share the state of the machine:

```bash
SESSION=compilers-2026-12 RUNS="2026-11@2026-11 2026-12@2026-11" ./run_all.sh
```

Results go to `results/sessions/SESSION/RUN/` (with `manifest.txt`), comparisons to
`report/versions/SESSION/`. Only runs of the same session are compared. Engines where nothing
changed (Cmajor and C++ when only Faust moves, for instance) give the noise of the session:
±0.3 % in geometric mean in the sessions below.

The `best-fm` engine depends on an fcautotool election made with the toolchain's faust:
`TOOLCHAIN=NAME tools/autotune_all.sh` writes `results/elections/NAME/`.

## Measured sessions

| session | comparison | page |
| --- | --- | --- |
| `compilers-2026-12` | November and December 2026 compilers, November ports | [compilers-2026-12.md](compilers-2026-12.md) |
| `onda-pr2` | Onda ports of PR #2, with both toolchains | [onda-pr2.md](onda-pr2.md) |
| `faust-2.98.3` | Faust 2.98.3 against the Faust of the previous main results, controls fixed and in motion | [faust-2.98.3.md](faust-2.98.3.md) |
| `2026-12-25` | Onda ports of PR #2 against the former ones, with Faust 2.98.3 and Cmajor 1.0.3415, controls fixed and in motion | [2026-12-25.md](2026-12-25.md) |
| `2026-12-26-flow-mlir` | One run: the Flow ports through the MLIR backend of Flow, against the Faust engines only | [2026-12-26-flow-mlir.md](2026-12-26-flow-mlir.md) |
