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
