# November and December 2026 compilers

Session `compilers-2026-12`, 16 December 2026, Apple M5, the same ports on both sides
(`sources/2026-11`, the `dsp/` of commit 02140ee). The ratios below are therefore **the effect
of the compilers alone**. Comparison page:
[`report/versions/compilers-2026-12/`](../../report/versions/compilers-2026-12/2026-11@2026-11-vs-2026-12@2026-11.html).

| | November (`toolchains/2026-11.env`) | December (`toolchains/2026-12.env`) |
| --- | --- | --- |
| Faust, `cpp-*` and `llvm-*` engines | master-dev `0b21bae83` (2.95.3) | master-dev `bbf112ac0` (2.97.0) |
| Faust, `ocpp*` and `best*` engines | certification-7 `7db73ba19` (2.94.1) | master-dev `bbf112ac0` (2.97.0) |
| Onda | 0.9.2 | 0.9.4 |
| YUP (YDSP) | `a25ec06f` | `8a33443f` (3.0.0) |
| Cmajor, clang, faustlibraries, LLVM of libfaust | 1.0.3209, Apple clang 21, `cd7555d`, LLVM 21.1.8 | unchanged |

Ratio time(December) / time(November); below 1, December is faster. Geometric mean over 38
programs, then the number of programs faster / within 5 % / slower:

| language | best engine | best strict (IEEE) | best fast-math |
| --- | --- | --- | --- |
| Faust | **0.961** (5 / 23 / 10) | 0.930 (4 / 29 / 5) | 0.962 (5 / 23 / 10) |
| Onda | **0.998** (0 / 38 / 0) | 0.999 | 0.998 |
| YDSP | **0.820** (25 / 5 / 8) | 0.833 (24 / 11 / 3) | 0.816 (25 / 5 / 8) |
| Cmajor (control) | 0.998 (0 / 38 / 0) | 1.001 | 1.000 |
| C++ (control) | 1.001 (0 / 38 / 0) | 1.002 | 1.000 |

Cmajor and the hand-written C++, where nothing changed, stay within ±0.2 %: the differences
below are effects of the compilers, not noise. The `onda-pr2` session, measured an hour later,
gives the same figures for Faust (0.961) and YDSP (0.816).

![Faust](../../report/versions/compilers-2026-12/2026-11@2026-11-vs-2026-12@2026-11-faust.svg)

![YDSP](../../report/versions/compilers-2026-12/2026-11@2026-11-vs-2026-12@2026-11-ydsp.svg)

## Faust: from 2.95.3 and cert-7 to 2.97.0

### What changed in the compiler

The history (466 commits from `0b21bae83` to `bbf112ac0`) reads in two parts:

1. **The certification-7 work is merged into master-dev** (rebased: its commits have other
   hashes there; the rebased tip of cert-7 is `5d087780b`). It brings the n-ary normal form
   (`9c375ee04`), certified intervals, and the rewrites of the computation form, each with a
   switch: shared sums (`-shs`), long sums split into partial sums (`-sl`), small exact
   weights (`-xw`), reciprocals (`-rcp`), late takes (`-lt`), integer arithmetic (`-in`),
   then, for C, C++ and ocpp, the *settled regime* (`-st`), the call memo (`-mc`) and the
   select guards (`-gt`).
   **In November, the `ocpp*` and `best*` engines already had all of this** (cert-7); the
   `cpp-*` and `llvm-*` engines (2.95.3) had none of it.
2. **76 commits after cert-7**, including two new switches on by default:
   - `-im` (*inline math*, `2720873ff`, `f131b3c41`): in single precision, `sinf`, `cosf`
     and `tanhf` are replaced by polynomials written by Faust (at most 2 ulp), in C, C++ and
     ocpp, scalar and `-vec`; with `-im`, ocpp's families of terms go through a vectorizable
     "term loop" (`3f8c0f15b`, `213bbb88a`);
   - `-sip` (`df07c84c8`): a power of two moved into a power (DPW oscillators);
   - and rewrites of the normal form without a switch: affine sums written around their root
     (`c56216217`, `582e45661`, `821ac9928`, `03db94115`), the power of a monomial read as the
     repeated monomial (`5f8190bd9`), integer powers as products (`6d50b8464`, `b9ef3fc15`).

The options of the `best-fm` engines were elected again with 2.97 (`results/elections/2026-12/`).
None of these commits changes FMA contraction (no pragma) or `-ftz` (still 0).

### What the measurement shows

Ratio December / November per engine, geometric mean over the 42 programs:

| `cpp-scal` IEEE | `cpp-vec` IEEE | `ocpp` IEEE | `cpp-scal` fm | `cpp-vec` fm | `cpp-vec-acc` | `llvm-scal` | `llvm-vec` | `ocpp` fm | `best-fm` |
| ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: |
| 0.731 | 0.827 | 0.940 | 0.721 | 0.819 | 0.873 | 0.973 | 0.947 | 0.937 | 0.922 |

- **The `-lang cpp` backend gains 27 %**: it receives the whole certification at once. The
  largest gains are those of the *settled regime* and the call memo, with fixed parameters (the
  favourable case, see `docs/param-motion.md`): `hoa_octo` ×0.04 to ×0.06, `pitch_shifter`
  ×0.16, `flute` ×0.26, `virtual_analog` ×0.52, `dattorro` ×0.61.
- **The best Faust engine gains only 4 %**, because November's cert-7 engines already had
  these gains. What is new for them comes from `-im` and the term loop: `additive64` ×0.15
  (`best-fm` 81.9 → 24.1 ns; strict ×0.18), `tanh_drive` ×0.30, `fm_pad` ×0.31, `sine` ×0.83.
- **Regressions** (fastest engine of each month):
  - `autopan` ×1.28 (ocpp ×1.48 to ×1.61): **`-im`**. The inline `tanh` and `sin`/`cos` are
    slower than Apple's libm here; with `-noim`, ocpp goes back from 5.18 to 3.30 ns
    (fcautotool's flash bench, same machine).
  - `exciter` ×1.16 (ocpp ×1.37 to ×1.44): no switch recovers it (all at 7.19 ns, cert-7:
    5.38 ns). Partly `5f8190bd9` (power of a monomial): the cube of the saturation, `(g·x)³`,
    becomes `g³·x³` with two `faustpower<3>` in the loop; ocpp goes from 6.52 to 7.20 ns on
    this commit alone. The rest, 5.4 → 6.8 ns, predates 10 December (before `c56216217`) and
    is not attributed.
  - `diode_ladder` ×1.13 (`ocpp-fm` ×1.23): partly the shared sums, `-noshs` brings ocpp from
    14.2 back to 13.0 ns (cert-7: 11.4 ns); the rest is not attributed.
  - `moog_vcf` ×1.34, `noise_gate` ×1.25, `crybaby`: LLVM engines (`llvm-scal` ×1.34, ×1.29,
    ×1.45), not attributed.
  - `diffuser32` in `-vec`: `cpp-vec` ×1.54 to ×1.89, `llvm-vec` ×2.55; the vector code goes
    from 66 to 176 loops (each allpass split into more loops, probably the IIR nodes of the
    normal form and `29e7accc3`); unverified hypothesis.
- **`-vec` and Accelerate**: `cpp-vec-acc` gains only ×0.873; with `-im`, `sinf`/`cosf`/`tanhf`
  are no longer calls that `-fveclib=Accelerate` can replace with its vector versions.

### Correctness

- **The LLVM backend of 2.97 computes wrong results on `flute` and `virtual_analog`**: relative
  difference to the other engines of 0.26 and 0.83 (November: 4e-4 and 0), for `llvm-scal`,
  `llvm-vec` and `llvm48`. The C++ and ocpp engines of 2.97 agree with each other and with the
  ports.
- **`virtual_analog` changed value.** In November, `cpp-scal` (2.95.3) matched the four
  independent ports (Onda, Cmajor, C++, YDSP) exactly and cert-7 was 0.75 % away from them; in
  December, `cpp-scal` and `ocpp` (2.97) agree with each other, 0.75 % away from the four ports.
  The cert-7 normal form, kept in 2.97, changes what this program computes: which of the two
  outputs is right remains to be established.
- The `cpp-scal` reference itself changed (normal form, single-precision smoothers written by
  their error `727996a11`, `-im`): the differences of the ports on `flute` go from 2e-5 to
  1.5e-3. The harness compares each run with the `cpp-scal` of its own toolchain.

## Onda: from 0.9.2 to 0.9.4

No measurable effect: ×0.998, no program outside ±5 %, and the same (×0.999) on the rewritten
ports of PR #2 (session `onda-pr2`).

The visible change of 0.9.3 is the **default floating-point mode**: reassociation, FMA
contraction and ignoring the sign of zero are now allowed without `--fast-math`
(`--strict-math` for strict arithmetic, the former default). `build.sh` passes `--strict-math`
to the `onda` engine when the compiler knows it; without that, the comparison would have mixed
a change of contract with the change of the compiler. The other changes concern the language
and the standard library (declared latency, `onda fmt`, envelopes, smoothers), which the ports
do not use, and two MIR passes (masks for counters that wrap on a power of two, ordered
reductions) with no effect here.

## YDSP: from YUP `a25ec06f` to 3.0.0

×0.820: the compiler that improves most over this period. Most of the change is "YDSP
improvements" (#271, `2fc64276`, 25 November): SLP vectorizer, distribution of the sample loop,
SSA form, scheduling, promotion of state arrays to registers, fast-math passes, and a revised
version of the asmjit fix for AArch64 stack offsets (x16 is now reserved only when the stack
exceeds the reach of the offsets). #308 only concerns x86-64; #309 adds a C backend without
changing the asmjit JIT measured here.

- Gains: `additive64` ×0.19 (173.6 → 32.5 ns), `hoa_decoder` ×0.40, `fir32c` ×0.49,
  `violin` ×0.52, `hoa_octo` ×0.57, `clarinet` ×0.57, `dattorro` ×0.60, `biquad8` ×0.63,
  `zita_rev` ×0.72.
- Regressions: `svf_mod` ×1.46, `filter_bank` ×1.42, `exciter` ×1.38, `distortion` ×1.26,
  `freeverb` ×1.12, `autopan` ×1.10, not attributed.

YUP 3.0.0 returns the compiled graph in a `std::unique_ptr` and `yup_dsp_jit` depends on
`yup_yaml` and `yup_audio_mpe`: `tools/ydsp/` adapts to both versions.

## Cmajor and C++

Unchanged (Cmajor 1.0.3209, Apple clang 21): they are the controls of the session.

## Limits

- The fcautotool elections are made with fixed parameters, by a jury that ignores the switches
  of 2.97: see
  [orlarey/faustcompilerbenchtool#2](https://github.com/orlarey/faustcompilerbenchtool/pull/2)
  (candidates `noim`, `nosl`, `nofam`, `noshs`, `--motion`, and a single-precision check of
  `-im`).
- Everything is measured with fixed parameters: the gains of the *settled regime* and the call
  memo are those of the best case.
- November's libfaust had been built with an unrecorded LLVM. The 2026-11 toolchain rebuilds it
  with LLVM 21.1.8: its `llvm-*` engines differ from the figures committed on 25 November
  (`flute`, `llvm-scal`: 37.4 ns committed, 26.8 ns rebuilt).
