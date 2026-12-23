# Faust 2.98.3

Session `faust-2.98.3`, 23 December 2026, 5:02 to 6:53, Apple M5, the same ports on both sides
(`dsp/` of commit 55dc408). Only Faust changes between the two toolchains, so the ratios below are
**the effect of the Faust compiler alone**, and the five other languages are controls. Comparison
page:
[`report/versions/faust-2.98.3/`](../../report/versions/faust-2.98.3/results-2026-12-vs-faust-2.98.3.html).

| | before (`toolchains/results-2026-12.env`) | after (`toolchains/faust-2.98.3.env`) |
| --- | --- | --- |
| Faust, `cpp-*` and `llvm-*` engines | master-dev `0b21bae83` (2.95.3) | master-dev `e0f4770bd` (2.98.3) |
| Faust, `ocpp*` and `best*` engines | certification-7 `7db73ba19` (2.94.1) | master-dev `e0f4770bd` (2.98.3) |
| election of the `best*` engines | `results/elections/2026-11` | `results/elections/faust-2.98.3` |
| Onda, YUP (YDSP), Cmajor, Flow | 0.9.4, `a25ec06f`, 1.0.3209, `33d1e355` | unchanged |
| clang, faustlibraries, LLVM of libfaust | Apple clang 21, `cd7555d`, LLVM 21.1.8 | unchanged |

"Before" is the toolchain of the main results of 22 December (commit b82a5c4). The "after" run has
replaced them in `results/`; the certification-7 branch is described in
[certification-7.md](certification-7.md).

**In short.**

- The best Faust engine of each program gains 7 % in strict mode and 4 % with fast-math; the
  default `-lang cpp` code gains about 30 %.
- These gains, and the regressions, are those of 2.97.0: **2.98.3 generates the same C++ and ocpp
  code as 2.97.0** on the 42 programs. What 2.98 changes lies elsewhere.
- The LLVM engines still compute wrong results on `flute` and `virtual_analog`.

## Results

Ratio time(2.98.3) / time(before); below 1, 2.98.3 is faster. Geometric mean over 38 programs, then
the number of programs faster / within 5 % / slower:

| language | best engine | best strict (IEEE) | best fast-math |
| --- | --- | --- | --- |
| Faust | **0.964** (5 / 25 / 8) | **0.933** (4 / 29 / 5) | **0.964** (5 / 25 / 8) |
| Onda (control) | 0.998 (1 / 37 / 0) | 1.000 | 0.998 |
| YDSP (control) | 1.001 (0 / 37 / 1) | 1.008 | 1.000 |
| Cmajor (control) | 0.998 (1 / 37 / 0) | 0.999 | 0.998 |
| C++ (control) | 0.998 (0 / 38 / 0) | 0.997 | 0.999 |
| Flow (control) | 0.998 (0 / 38 / 0) | 1.000 | 0.998 |

![Faust](../../report/versions/faust-2.98.3/results-2026-12-vs-faust-2.98.3-faust.svg)

The speed of each language relative to the best Faust engine (above 1, faster than Faust) moves
accordingly:

| | Onda | Cmajor (C++ / JIT) | YDSP | C++ | Flow |
| --- | --- | --- | --- | --- | --- |
| strict, before → after | 0.75 → 0.70 | 0.48 → 0.44 / 0.50 → 0.47 | 0.51 → 0.47 | 0.75 → 0.70 | 0.74 → 0.69 |
| fast-math, before → after | 0.57 → 0.55 | 0.35 → 0.34 / 0.40 → 0.39 | 0.44 → 0.43 | 0.62 → 0.60 | 0.62 → 0.60 |

## 2.98.3 is 2.97.0 for generated C++

18 commits separate 2.97.0 (`bbf112ac0`) from 2.98.3 (`e0f4770bd`). None is an optimization:

- `fed2660e5` (2.98.1): a function written by rules can be passed as an argument;
- `407e4d962`, `b7fcbdecc` (2.98.2): in the LLVM JIT, `isnan` and `isinf` are given by libfaust, an
  unresolved foreign function refuses the factory, and the Bessel functions are called on doubles
  in single precision;
- `dd7433771` (2.98.2): whole numbers are written `50.0f` instead of `5e+01f`;
- `800d57edd`, `e3b9e8c0c` (2.98.3): two fixes of the C backend and of the merging of
  subcontainers;
- the memory-layout option `-mem-th`, a fix of the SuperCollider architecture, the `faustprobe`
  tool, documentation and the version commits.

The two compilers were run on the 42 programs of the bench with the options of four engines
(`-lang cpp`, `-lang cpp -vec -vs 32`, `-lang ocpp`, `-lang ocpp -nost -nomc`): the 168 pairs of
files are identical once the literals are compared by value.

The times agree. Each engine finds again the ratio that 2.97.0 had in the
[`compilers-2026-12`](compilers-2026-12.md) session, against the same two Faust revisions
(geometric mean over the 42 programs):

| | `cpp-scal` IEEE | `cpp-vec` IEEE | `ocpp` IEEE | `cpp-scal` fm | `cpp-vec` fm | `cpp-vec-acc` | `llvm-scal` | `llvm-vec` | `ocpp` fm | `best-fm` |
| --- | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: |
| 2.97.0 | 0.731 | 0.827 | 0.940 | 0.721 | 0.819 | 0.873 | 0.973 | 0.947 | 0.937 | 0.922 |
| 2.98.3 | 0.732 | 0.828 | 0.942 | 0.726 | 0.826 | 0.871 | 0.972 | 0.948 | 0.940 | 0.924 |

The causes are therefore those given in
[compilers-2026-12.md](compilers-2026-12.md#what-changed-in-the-compiler): the certification-7 work
merged into master-dev, inline math (`-im`) and the term loop of ocpp. The sections below only
give the figures of this session.

## Gains

Fastest Faust engine, ns per sample:

| program | strict | fast-math |
| --- | --- | --- |
| `additive64` | 175.8 → 31.9 (×0.18) | 77.2 → 23.3 (×0.30) |
| `tanh_drive` | 1.51 → 0.59 (×0.39) | 1.40 → 0.56 (×0.40) |
| `fm_pad` | 14.5 → 6.25 (×0.43) | 6.04 → 4.34 (×0.72) |
| `sine` | 2.40 → 2.02 (×0.84) | 2.25 → 1.84 (×0.82) |
| `flanger` | within 5 % | 2.26 → 2.07 (×0.92) |

The default `-lang cpp` code gains much more, ×0.71 in strict mode over the 38 programs, because
2.95.3 had none of the certification-7 rewrites: `hoa_octo` 25.4 → 1.49 ns, `pitch_shifter`
10.2 → 1.84, `flute` 28.1 → 7.62, `virtual_analog` 16.3 → 8.50. The best Faust engine does not
gain there: cert-7 was already as fast on these programs.

## Regressions

All were present in 2.97.0. ns per sample, strict unless noted:

| program | best engine, strict / fast-math | engines concerned |
| --- | --- | --- |
| `diffuser32` | ×1.54 / within 5 % | `cpp-vec` 15.9 → 30.0; `llvm-vec` 15.1 → 38.4 |
| `autopan` | ×1.45 / ×1.32 | `ocpp` 4.35 → 6.70; `ocpp-fm` 3.64 → 5.55 |
| `moog_vcf` | ×1.10 / ×1.36 | `cpp-vec` 6.72 → 7.86; `llvm-scal` 3.62 → 4.93 |
| `noise_gate` | within 5 % / ×1.25 | `llvm-scal` 1.85 → 2.32 |
| `diode_ladder` | within 5 % / ×1.15 | `ocpp-fm` 11.5 → 14.2; `best-fm` 10.1 → 11.7 |
| `exciter` | ×1.09 / ×1.14 | `ocpp` 7.55 → 10.9; `llvm-scal` 7.84 → 10.2 |
| `svf_mod` | ×1.10 / within 5 % | `ocpp` 5.78 → 6.53 |
| `frenchbell`, `biquad8`, `compressor` | within 5 % / ×1.08, ×1.06, ×1.05 | |

`autopan` comes from `-im`: with `-noim`, the 2.97 ocpp code returned to its former speed. The
other causes, known or not, are discussed in
[compilers-2026-12.md](compilers-2026-12.md#what-the-measurement-shows).

## Parameters in motion

This session also ran the motion pass (`MOTION=1`): the controls of `dsp/NAME.params` do not
move, move by steps, or move all the time. Ratio 2.98.3 / before over the 38 programs:

| | static | steps | moving |
| --- | ---: | ---: | ---: |
| best strict engine | 0.932 | 0.925 | 0.926 |
| best fast-math engine | 0.961 | 0.960 | 0.949 |
| `cpp-scal` IEEE | 0.712 | 0.804 | 0.850 |
| `ocpp` IEEE | 0.935 | 0.930 | 0.926 |
| `best-fm` | 0.915 | 0.914 | 0.913 |

- **The gain of the best engine does not depend on the controls**: both sides already had the
  settled regime and the call memo, through cert-7.
- **Half of the gain of `-lang cpp` does.** 2.95.3 took the same time whether the controls moved or
  not (×1.01); 2.98.3 takes ×1.20 when they move, like ocpp (×1.25). On `flute`, `cpp-scal` goes
  from 28.3 to 7.65 ns with fixed controls, but only from 26.8 to 21.0 when they move.
- **`hoa_octo` becomes slower than before when its controls move**: `cpp-scal` 31.9 → 62.4 ns
  (×1.96), against 25.4 → 1.49 when they do not. ocpp behaves the same in both versions (62 ns).
  Other losses of `cpp-scal` in motion: `moog_vcf` ×1.22, `autopan` ×1.14, `distortion` ×1.13.

## Correctness

- **The LLVM backend still computes wrong results on `flute` and `virtual_analog`**: relative
  difference to `cpp-scal` of 0.26 and 0.83 for `llvm-scal`, `llvm-vec` and `llvm48`, as in 2.97.0
  (before: at most 1e-3 and 0). The cause is the smoother that the normal form rewrites as a
  weighted sum. The fix, on the Faust branch `fix-irm-error-form` (`d6f3c0643`, `04096be00`), is
  not in 2.98.3.
- `virtual_analog` keeps the value it took in 2.97.0: `cpp-scal` and `ocpp` agree with each other,
  0.76 % away from the ports, which compute what 2.95.3 did.
- **The fast-math ocpp engines leave the other engines on `clarinet` and `violin` when the controls
  move**: relative difference to the strict witness of 0.15 and 0.13 in the steps scenario, 0.05 and
  0.04 in the moving one, against at most 3e-4 for `cpp-scal-fm`, `llvm-scal` and the C++ port.
  With fixed controls they agree. This is not new (cert-7 gives the same figures) and does not come
  from the settled regime (`ocpp-nost-fm` does the same). Strict ocpp is exact. Not attributed.
- Every output of the three passes is finite.

## Quality of the measurement

- The machine was idle: the engines that no Faust compiler touches keep the same time on both
  sides, ×1.001 in the strict pass and ×0.999 in the fast-math one. Per program, their median
  moves by more than 5 % only on `hoa_decoder`, a variant left out of the means.
- Some isolated control engines jump by 10 to 55 %, in one direction or the other: mainly YDSP on
  `noise`, the C++ of Cmajor on `tanh_drive`, the JIT of Cmajor on `noise_gate`. Both programs with
  the largest jumps were measured twice more. On `noise`, no Faust engine moved by more than 5 %.
  On `tanh_drive`, some engines of the "before" side moved by up to 14 %: its ratio (×0.39) is known
  to about 15 %, which does not change the conclusion. The figures of the page are those of the
  session; the reruns are not merged.
- Three earlier attempts of the same session, on 22 and 23 December, were discarded: two because
  other work was running on the machine, one because it was interrupted.
- `best-fm` was elected with fixed controls.

## Reproducing

```bash
tools/toolchain.sh results-2026-12
tools/toolchain.sh faust-2.98.3
TOOLCHAIN=faust-2.98.3 tools/autotune_all.sh
SESSION=faust-2.98.3 RUNS="results-2026-12 faust-2.98.3" MOTION=1 ./run_all.sh
```

`CMAJ` and `CMAJ_DYLIB` must name a build of Cmajor 1.0.3209.
