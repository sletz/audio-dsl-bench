# Audio DSL bench: onda, Faust, Cmajor, YDSP, C++ and Flow

The same 38 DSP programs, written in four audio DSP languages, by hand in plain C++ and in Flow, and
timed on one harness, with the same input, block size and sample rate:

| Language | What it is | How it is measured here |
| --- | --- | --- |
| [Faust](https://faust.grame.fr) | functional block-diagram language, compiled to C++, LLVM and others | Faust 2.98.3, 13 builds: C++ (`-lang cpp`, `-scal`, `-vec`, Accelerate), LLVM JIT, and the `-lang ocpp` backend (default options, options elected by `fcautotool`, fixed sample rate) |
| [onda](https://github.com/onda-lang/onda) | DSP language with a Rust compiler and an LLVM backend | AOT object, strict and `--fast-math` |
| [Cmajor](https://cmajor.dev) | C-like language with processors, graphs and endpoints | the C++ from `cmaj generate`, compiled by clang, and Cmajor's own LLVM JIT |
| YDSP | the JIT-compiled DSP language of the [YUP](https://github.com/kunitoki/yup) framework (`yup_dsp_jit`), with Cmajor-style processors and a Faust-style graph algebra | its asmjit backend, strict and `fastMath` |
| C++ | the baseline: each program written by hand as a plain C++17 class, the way a DSP developer writes it for speed (no intrinsics, pragmas or libraries) | Apple clang `-O3`, strict and `-ffast-math` |
| [Flow](https://github.com/flooooooooooow/flow) | a statically typed systems language compiled to C, with declarative blocks for dynamical systems; it has no signal model, so state, sample loop and buffers are written by hand, as in C, after the C++ port | its self-hosted `flowc` 2.0.0 to C in library mode, then Apple clang `-O3`, strict and `-ffast-math` |

Faust is the reference: every result below is a speed relative to the fastest Faust build of the
same floating-point contract (strict IEEE, or fast-math). Measured in December 2026 on an Apple
M5, f32, 48 kHz, 256-frame blocks. Raw numbers in `results/`, full tables, findings and the
sources side by side in the report, `report/audio-dsl-bench.html`, also online at
<https://sletz.github.io/audio-dsl-bench/>.

To run the same benchmark on x86-64 Linux, see the [Linux reproduction guide](tools/linux/README.md).

<picture>
  <source media="(prefers-color-scheme: dark)" srcset="report/languages-dark.svg">
  <img alt="Speed of onda, Cmajor, YDSP, hand-written C++ and Flow relative to the best Faust build: one panel per language, one bar per program from x1, for 38 programs in seven categories, strict IEEE and fast-math, log scale. Geometric means, strict: onda x0.89, Cmajor x0.50, YDSP x0.47, C++ x0.70, Flow x0.69; fast-math: onda x0.71, Cmajor x0.39, YDSP x0.42, C++ x0.59, Flow x0.60. The clearest wins over Faust are onda on autopan, noise_gate, zita_rev and fdn8, C++ and Flow on zita_rev, mixer16 and moog_vcf, Cmajor on noise_gate, YDSP on diffuser32 and moog_vcf." src="report/languages-light.svg">
</picture>

## Results

Geometric means; above ×1 the language (or the C++ port) is faster than Faust.

| | best Faust, strict | best Faust, fast-math | Faust without ocpp, strict | Faust without ocpp, fast-math |
| --- | ---: | ---: | ---: | ---: |
| onda | ×0.89 | ×0.71 | ×1.15 | ×1.04 |
| Cmajor (faster of its C++ and its JIT) | ×0.50 | ×0.39 | ×0.64 | ×0.58 |
| YDSP | ×0.47 | ×0.42 | ×0.60 | ×0.62 |
| C++, hand-written | ×0.70 | ×0.59 | ×0.90 | ×0.86 |
| Flow | ×0.69 | ×0.60 | ×0.88 | ×0.87 |

Over the 38 programs. "Faust without ocpp" leaves out the `-lang ocpp` backend and keeps `-lang cpp`,
the default one, and LLVM, with every option. On the 20 Faust examples alone, the best Faust is
further ahead of onda, C++, Flow and YDSP (×0.87, ×0.68, ×0.68 and ×0.45 strict) than on the 18
programs written for the benchmark (×0.92, ×0.72, ×0.70 and ×0.49), but not of Cmajor (×0.54 against
×0.45): the examples smooth their parameters, which the settled regime of Faust computes once per
block while they hold still.

Since 26 December 2026, the onda ports are those of
[pull request #2](https://github.com/sletz/audio-dsl-bench/pull/2) (Francesco Cameli), and Cmajor is
1.0.3415. With the same compilers, the new ports take ×0.79 the time of the former ones: onda goes from
×0.70 to ×0.89 of the best Faust in strict mode, from ×0.55 to ×0.71 with fast-math. Part of the gain is
work that the ports now do by hand (explicit `fma()`, tests that a smoothed parameter has settled) and
that the ports of the other languages do not:
[docs/versions/2026-12-25.md](docs/versions/2026-12-25.md) details it.

These results use Faust 2.98.3 for every Faust engine since 23 December 2026. Before, they mixed
Faust 2.95.3 and the `master-dev-certification-7` branch, now merged: what changed from one to the
other is measured in [docs/versions/faust-2.98.3.md](docs/versions/faust-2.98.3.md), and the
history of the branch is in [docs/versions/certification-7.md](docs/versions/certification-7.md).

Fastest engine per program, strict: Faust 18, onda 15, C++ 3, Flow 2, Cmajor and YDSP 0;
fast-math: Faust 23, onda 9, C++ 3, Flow 3, Cmajor and YDSP 0. C++ and Flow, which compute the
same operations, share their wins by small margins: together 5 in strict mode, 6 with fast-math.

**How far from the optimum.** Taking the fastest engine of all for each program would be ×1.18
faster than the best Faust build in strict mode and ×1.14 with fast-math: no engine is best
everywhere, Faust is not the fastest on 20 and 15 of the 38 programs. From below,
`tools/loop_bound.py` computes the machine floor of the sample loops it can read (22 programs:
no libm call, no split or nested loop), from latencies and issue rates measured on the M5 by
`tools/m_latency.c`. In strict mode the fastest code runs within 0.9 to 1.15 of the floor of the
leanest analysed instruction sequence on 8 of 22 programs (median ×1.08); with fast-math on 7 of
22 (median ×1.02). Where the code is at the floor, a further gain needs fewer instructions or
shorter recurrences, a rewrite of the computation, not better scheduling.

- **Faust** is fastest on most oscillators, filters and delay lines, mostly through its `-lang ocpp`
  backend, which reorders operations and reads delay lines one sample ahead (dattorro: 2.76 ns for
  the options elected by fcautotool with fast-math, against 5.2 for the C++ and Flow ports and
  7.6 to 10.9 for onda, Cmajor, YDSP and `-lang cpp`). It writes sines and hyperbolic tangents as
  polynomials that clang inlines and vectorizes: additive64 takes 32.2 ns in strict mode against
  60.8 for onda and 170 for the C++ port, tanh_drive 0.60 against 1.02 and 1.78. Its settled regime
  computes the smoothed parameters, and what depends on them, once per block while they hold still:
  with the constant parameters of the benchmark, hoa_octo takes 0.65 ns with fast-math against 14.7
  for the C++ port; the gain disappears while a parameter moves. In the motion pass (35 programs
  with controls), `ocpp` is ×1.21 faster than the same code without the settled regime and the call
  memo when nothing moves, ×1.06 under steps, ×0.98 when the controls never settle. The worst program
  is hoa_octo, at ×0.51: its memo splits sine and cosine into separate calls that clang can no longer
  fuse. The best Faust fast-math build takes ×1.30 the time it took with fixed controls; hoa_octo goes
  from 0.64 to 20.2 ns. The other languages slow down less when the controls move (×1.03 to
  ×1.05 with fast-math, ×1.11 for onda, whose ports test for settled parameters on a few programs) and
  come closer: in strict mode, from fixed controls to controls that
  never settle, onda goes from ×0.87 of the best Faust to ×0.96, C++ from ×0.69 to ×0.82, Flow
  from ×0.68 to ×0.81, Cmajor from ×0.51 to ×0.61 and YDSP from ×0.47 to ×0.56.
- **onda** is the fastest of all on 15 programs in strict mode. It wins where its state stays in
  registers (noise_gate ×2.17 strict, moog_vcf ×1.25, svf_mod ×1.22), on the delay networks (zita_rev
  ×2.17, fdn8 ×1.95, diffuser32 ×1.33), and where the port does what a compiler could: autopan (×3.95)
  skips the `tanh` that the default `shape` of 0 makes useless and computes the settled phase once
  per block (×1.25 when the controls move), fir32c (×1.50) is a transposed FIR written with explicit
  `fma()`. It loses most on hoa_octo (×0.09), the clarinet (×0.38, slower than with the former port),
  dattorro (×0.41), fm_pad, the flute (×0.50) and freeverb, and with fast-math on the FIR and the
  delay-line programs (fir32c, tapiir, dattorro).
- **Cmajor** beats the best Faust on noise_gate (×1.58, behind onda) and diode_ladder (×1.06), and is
  level with it on svf_mod, in strict mode; its JIT takes 6 % less time than its generated C++ on average.
  Its runtime runs the processor one frame at a time and exchanges audio by copies: about 2 ns per
  sample, much more with many channels (hoa_decoder ×0.11, mixer16 ×0.24).
- **YDSP** beats the best Faust on diffuser32 in strict mode (×1.22, behind onda) and on
  moog_vcf (×1.21) and is level on diode_ladder (×1.00). Strict, it keeps transcendentals on scalar
  libm, which costs it most, with the programs that Faust settles, on additive64, tanh_drive, fm_pad
  and autopan; with `fastMath`, tanh_drive falls from 3.09 to 0.93 ns. Its FIR (fir32c) and its
  matrices (hoa_decoder) are also among its weakest programs.
- **C++**, written by hand, is level with the C++ that `faust -lang cpp` generates (×0.97) in strict
  mode, 1.59 times faster than Cmajor's, and behind `ocpp` (×0.73) and onda (×0.78). Alone or
  with the Flow port, it is the fastest of all on mixer16 (×1.2, ×1.7 with fast-math), exciter
  (×1.24), the violin (×1.1, ×1.2 with fast-math), compressor and karplus (×1.15 with fast-math); it
  also beats the best Faust on zita_rev (×1.4) and greyhole (×1.1), and equals onda on moog_vcf (×1.36
  with fast-math). It loses where Faust rewrites the computation: hoa_octo (×0.08), the flute
  (×0.28) and virtual_analog (×0.50), whose smoothed parameters Faust settles, additive64 (×0.19) and
  tanh_drive (×0.33), whose sines and tangents it inlines, pitch_shifter (×0.19), peq10 (×0.41),
  freeverb and frenchbell (×0.60), and with fast-math on the delay lines that the elected options
  read ahead (tapiir, dattorro).
- **Flow**, whose ports follow the C++ ones operation for operation and reach clang as C, is
  level with the C++ port on average (C++ takes 0.99 of Flow's time strict, 1.01 with
  fast-math), with the same output bit for bit in the strict build. It is slower in strict mode
  on zita_rev (×0.80 of the C++ port's speed), peq10 (×0.89) and frenchbell (×0.92), where the
  calls that flowc adds after every local array change how clang compiles the sample loop (see
  below). With fast-math it is faster than the C++ port on flanger (×1.20), peq10 (×1.16) and
  diode_ladder (×1.14); the loops of flanger and diode_ladder have the same instructions in
  both, so the gap lies in how clang places and schedules them.

## Engines

Each benchmark executable links 25 engines and runs them on the same buffers (16 input and output
channels), interleaved and shuffled. The name is the one printed by `bench` and used in the report.

| Language | Engine | What runs |
| --- | --- | --- |
| Faust 2.98.3 | `cpp-scal`, `cpp-vec` | `faust -lang cpp`, `-scal` or `-vec -vs 32`, clang `-O3` with its default contract (FMA) or at `-ffp-contract=off` (the IEEE pass) |
| | `cpp-scal-fm`, `cpp-vec-fm`, `cpp-vec-acc` | the same with `-ffast-math`; `cpp-vec-acc` adds `-fveclib=Accelerate` |
| | `llvm-scal`, `llvm-vec`, `llvm48` | `libfaustwithllvm` JIT, `-scal` or `-vec`; `llvm48` with the sample rate fixed at 48 kHz |
| | `ocpp`, `ocpp-fm`, `ocpp48` | `faust -lang ocpp`, strict or `-ffast-math`, `ocpp48` with a fixed sample rate |
| | `best-fm`, `best48-fm` | the options elected by `fcautotool` (`results/autotool/`), compiled with `-ffast-math` |
| onda | `onda`, `onda-fm` | AOT object (`--emit obj -b 256 --sr 48000`), strict or `--fast-math`, called through the raw ABI |
| Cmajor | `cmaj-cpp`, `cmaj-cpp-fm` | the C++ class of `cmaj generate --target=cpp`, clang `-O3` (IEEE pass: `-ffp-contract=off`) or `-O3 -ffast-math` |
| | `cmaj-jit`, `cmaj-jit-fm` | Cmajor's LLVM JIT (`libCmajPerformer`), optimisation level 3, or 4 (fast maths) |
| YDSP | `ydsp`, `ydsp-fm` | YUP's JIT for the host CPU (NEON, 4 lanes), `fastMath` false or true (its default) |
| C++ | `cxx`, `cxx-fm` | the hand-written class of `dsp/NAME.cpp`, clang `-O3` (IEEE pass: `-ffp-contract=off`) or `-O3 -ffast-math` |
| Flow | `flow`, `flow-fm` | `dsp/NAME.flow` and the allocation footer `tools/flow_abi.flow`, compiled by `flowc` in library mode (no run-time checks) to C, then clang `-O3` (IEEE pass: `-ffp-contract=off`) or `-O3 -ffast-math` |
| | `flow-mlir` | the same port through Flow's MLIR backend, `mlir-opt`, `mlir-translate` and clang, strict only; not in the report, measured in the session [`2026-12-26-flow-mlir`](docs/versions/2026-12-26-flow-mlir.md) |

Faust LLVM marks every operation fast-math: its columns count as fast-math. The C++ backends of
Faust 2.98.3 write `sin`, `cos` and `tanh` as polynomials with explicit fused multiply-adds, in the
IEEE pass too; Faust LLVM and the other languages call libm or SLEEF.

## Programs

Thirty-eight measured programs in seven categories, each in `dsp/` as `NAME.dsp`, `NAME.onda`,
`NAME.cmajor`, `NAME.ydsp`, `NAME.cpp` and `NAME.flow`. Eighteen were written for the benchmark; twenty reproduce
emblematic programs of the Faust distribution (`examples/` of the Faust repository, named in the
table), most of them demos of the Faust libraries written out with their default settings:

| Category | Written for the benchmark | From the Faust examples |
| --- | --- | --- |
| Oscillators and sources | `sine`, `fm_pad` (2 FM voices + tanh), `additive64` (64 partials), `noise` (LCG + lowpass) | `virtual_analog` (generator/virtualAnalog), `bubble` (gameaudio/bubble, one drop into a freeverb) |
| Nonlinearities and dynamics | `tanh_drive` | `distortion` (dynamic/distortion), `compressor` (dynamic/compressor), `noise_gate` (dynamic/noiseGate), `exciter` (psychoacoustic/harmonicExciter) |
| Filters | `biquad8` (8 biquads in series), `peq10` (10-band parametric EQ), `svf_mod` (SVF with a modulated cutoff), `fir32c` (32-tap FIR) | `crybaby` (filtering/cryBaby), `moog_vcf` (filtering/moogVCF), `diode_ladder` (filtering/diodeLadder), `filter_bank` (filtering/filterBank, 10 octave bands) |
| Modulation and pitch | | `phaser` (phasing/phaser), `flanger` (phasing/flanger), `pitch_shifter` (pitchShifting/pitchShifter), `autopan` (misc/autopan) |
| Spatialization and mixing | `hoa_decoder_x` (order-3 2D ambisonic decoder, 7 to 8 channels), `mixer16_x` (16 channels, gain and pan) | `hoa_octo` (ambisonics/fourSourcesToOcto: 4 sources, order 3, 8 speakers) |
| Delays and reverbs | `freeverb`, `fdn8` (8-line FDN), `diffuser32` (32 allpasses), `zita_rev` (`re.zita_rev1_stereo`) | `dattorro` (reverb/dattorro), `greyhole` (reverb/greyhole), `tapiir` (delayEcho/tapiir, 6-tap feedback matrix) |
| Physical models | `clarinet`, `violin`, `frenchbell` (`pm.clarinet_ui_MIDI`, `pm.violin_ui_MIDI`, `pm.frenchBell_ui`) | `karplus` (physicalModeling/karplus), `flute` (physicalModeling/flute) |

The ports follow the Faust program, the Cmajor and YDSP ones after the onda port, the C++ ones
after the Cmajor port, the Flow ones after the C++ port: same
equations, same delay lengths, same order of operations where the language allows. For the
examples, bypass switches are dropped, mode switches stay on their default branch, and gate
buttons become a slider held at 1 (the string is plucked once, the bubble dropped once, the wind
instruments play a sustained note). Four examples get other defaults, because theirs make the
program trivial: `pitch_shifter` shifts by 5 semitones (default 0), `autopan` has its amount at 1
(default 0), `tapiir` has 0.05·(n+1) s delays and 0.1 tap gains (defaults 0), and `noise_gate`
keeps its -30 dB threshold, so with the benchmark's noise input it stays open and mostly measures
its detector. Four alternative onda writings (`fir32`, `hoa_decoder`, `mixer16`, `frenchbell_x`)
are measured but kept out of the means; they have no Cmajor, YDSP, C++ or Flow version.

Every engine's output is compared with Faust C++ over 4 s. In the IEEE pass, where no compiler
contracts multiply-adds (the onda ports write some `fma()` themselves), the strict onda, Cmajor, YDSP, C++ and Flow ports stay within 1.1·10⁻³
relative RMS of Faust, the largest on the flute, except on virtual_analog; several are bit-exact. In the default pass,
where clang fuses multiply-adds in the Faust reference, greyhole differs by 0.2 for every engine
that does not fuse, Faust's own included: its prime-length smoothing recursion amplifies the last
bit into slowly wandering delay lengths. On virtual_analog every port differs by 7.6·10⁻³,
in both passes: there it is Faust that moved, its 2.95.3 matched the ports. With
`-ffast-math`, clang reassociates the zero-delay-feedback loop of the C++ diode_ladder: 1.6·10⁻²
(its strict build is at 3·10⁻⁶); fixing the sample rate moves the one of `ocpp` by 7·10⁻³.

**Faust LLVM is wrong on two programs**, by 0.26 on the flute and 0.83 on virtual_analog: a defect
of 2.98.3, whose fix is not in that release. Its times stay in the tables, but it is never the
best Faust build there. While the controls move, the fast-math `ocpp` builds also leave the other
engines, by up to 0.15 on the clarinet and 0.13 on the violin; the strict `ocpp` does not.

### Sixty-two more programs

These were added in January 2027, in the same six forms and with their `dsp/NAME.params`. They are in
`run_all.sh` and in the lists of the report, and have no published times yet: every figure on this page is
over the thirty-eight above, and a program enters the report once `results/` holds its times.

| Category | Programs |
| --- | --- |
| Oscillators and sources | `saw_blep` (PolyBLEP sawtooth + one-pole lowpass), `supersaw` (7 detuned PolyBLEP sawtooths), `wavetable` (2 tables of 2048 points, interpolated, morphed), `dx_stack6` (6-operator phase modulation, DX7 algorithm 1), `pink_noise` (LCG + no.pink_noise filter), `velvet_noise` (no.velvet_noise: one signed impulse per period), `sync_saw` (hard-synced sawtooth, PolyBLEP), `pwm_blamp` (pulse with moving width + PolyBLAMP triangle), `kick808` (sy.kick, retriggered), `hihat6` (6 square waves, band-pass, high-pass, envelope), `poly8` (8 voices: sawtooth, SVF, ADSR), `formant5` (5 parallel formants, after Klatt 1980), `lorenz` (Lorenz system, Euler steps) |
| Nonlinearities and dynamics | `cubic_os2` (cubic clipper, 2x oversampled), `limiter` (stereo lookahead limiter), `expander` (downward expander with hold), `deesser` (compressor driven by a sibilance band), `multiband3` (3-band compressor), `transient_shaper` (gain from a fast and a slow envelope), `agc_rms` (automatic gain, sliding RMS window), `tube_stage` (12AX7 stage: table from Koren, DC blocker), `wavefolder` (4 cells of a Buchla 259 folder), `bitcrusher` (sample-rate and word-length reduction), `diode_newton` (implicit diode clipper, Newton steps), `tape_hysteresis` (Jiles-Atherton equation, Runge-Kutta 4) |
| Filters | `lattice8` (8th-order lattice-ladder), `oberheim` (ve.oberheim, 4 outputs), `korg35` (ve.korg35LPF), `ladder_zdf` (ve.moogLadder), `tonestack` (Fender Bassman tone stack, 3rd order), `elliptic6` (fi.lowpass6e), `crossover3` (fi.crossover3LR4), `fir256` (direct 256-tap FIR), `allpass64` (64 first-order allpasses in series), `hum_notch8` (8 SVF notches in series), `geq31` (31-band third-octave equaliser) |
| Modulation and pitch | `chorus3` (3-tap stereo chorus), `freq_shifter` (single-sideband frequency shifter), `vocoder16` (16-band channel vocoder), `leslie` (rotary speaker: crossover, Doppler delays), `vibrato_lagrange` (de.fdelay3 moved by a sine), `granular8` (8 overlapping grains from a live buffer), `ring_mod` (ring modulator, sine carrier) |
| Spatialization and mixing | `foa_rotate` (first-order ambisonics: encoder, 3-axis rotation, 4 speakers) |
| Delays and reverbs | `tape_echo` (wavering delay, lowpass and tanh in the loop), `pingpong` (stereo cross-fed delay), `early24` (24 early reflections, after Moorer 1979), `jcrev` (re.jcrev), `spring` (dispersive allpasses in a feedback delay), `fdn16` (16-line FDN, Householder matrix), `conv1k` (direct 1024-point convolution) |
| Physical models | `modal32` (32 resonators, struck bar), `mesh8` (8x8 finite-difference membrane), `stiff_string` (64-point finite-difference string), `vocal_tract` (44-section Kelly-Lochbaum tube), `marimba` (bar of 50 modes + tube, retriggered) |
| Measures and networks | `lufs` (K-weighting + sliding mean square, BS.1770), `sdft32` (sliding DFT, 32 bins), `autocorr64` (running autocorrelation, 64 lags), `lms32` (32-tap normalised LMS echo canceller), `gru8` (GRU amplifier model, 8 units), `tcn8` (4 dilated causal convolutions, 8 channels) |

A program that `faustlibraries` already has calls it, so the Faust side is the library's own code. All ports
compute the same algorithm with the same state. Some limits are known:

- `modal32` holds 2 r cos(w) in single precision with w near zero. One last digit of it moves the output by
  1.7e-2, so its ports may differ from Faust by up to 5e-3.
- `conv1k`: the ports read a history stored twice, which keeps the window contiguous. Faust has no such form.
- `tape_hysteresis` computes both forms of the Langevin function and selects, in every port, as Faust does.
- `gru8` and `tcn8` have untrained weights, and `lms32` is fed two unrelated noises. The work is the same.
- The constants of `wavefolder` were not compared with the paper.
- Many of these ports were written from one description, so they are less fitted to each language than the
  first thirty-eight. Corrections by someone who knows the language are welcome.

## What the ports taught

Each port is written the way its compiler handles best, while staying ordinary code in that
language. These measurements, taken while porting, decided the form of the ports:

- **onda**: the `ins[i]`/`outs[i]` views cost a factor of 50 on hoa_decoder (named ports
  gathered in a local array instead), and control-rate math left in `sample:` a factor of 45 on
  mixer16 (computed in `block:` instead). The ports of pull request #2 share their structures in
  `dsp/common/`, call `fma()` where the source order allows it (13 programs), and on six programs
  (autopan, diode_ladder, distortion, filter_bank, flute, hoa_octo) test in `block:` whether the
  smoothed parameters have settled.
- **Cmajor**: parameters are `input event` endpoints whose handlers recompute the derived
  coefficients, Cmajor's way to keep control-rate math out of the sample loop (the generated C++
  ignores the `init` annotation of `input value` endpoints and reads a value endpoint through a
  per-frame ramp). The JIT prefers scalar state: biquad8 with its state in two `float[8]` took
  19.5 ns, in 16 scalars 7.2 ns (the generated C++ stayed at 18 ns: its state lives in memory
  from one frame to the next).
- **YDSP**: scalar state is kept in registers across the sample loop, and a delay line whose
  counter wraps at a constant (`i += 1; if (i >= 1008) { i = 0; }`) has its bounds proven. fdn8
  as a struct array of lines with a nested Hadamard loop took 44 ns, with named lines and scalar
  state 5.7 ns; freeverb and diffuser32 as graphs of one processor with a run-time `size`
  parameter took 14.8 and 33.9 ns, as single processors 4.4 and 19.2 ns.
- On peq10 the scalar form was slower in both Cmajor and YDSP, so that port keeps arrays.
- **YDSP and libm**: strict YDSP pays its scalar transcendentals more than the others: the 10
  `pow` of filter_bank cost about 5 ns each, the two `tanh` of autopan 4 ns each, and compressor
  falls from 10 to 5.8 ns without its per-sample `pow`. The ports keep the same equations as
  the other languages rather than rewriting them for YDSP.
- **greyhole** has 24 allpass lines of 16384 floats. Placed back to back, they sit exactly 64 KB
  apart and all fall into the same L1 cache sets; the onda, Cmajor and YDSP ports pad each line
  with 16 floats (onda: 121 to 43 ns, YDSP: 137 to 73 ns). Faust's generated C++ escapes this
  only partly, because small arrays happen to sit between its lines. This is a memory-layout
  choice the three languages let the author make, not a change of algorithm (the C++ port pads too).
- **C++**: state and coefficients belong in locals for the block. Coefficient arrays left in
  members are reloaded at every sample, since the output pointer may alias them (peq10: 22 to
  13 ns). On exciter, a nested ternary on the noisy sign of the signal compiles to branches that
  mispredict; with both sides computed first, clang selects (16 to 6.6 ns; Cmajor's generated
  C++ keeps the branch, 20 ns). freeverb runs its 8 combs side by side per sample, so their
  recurrences overlap (11.8 ns as one comb after the other over the block, 5.9 now).
- **Flow**: the ports follow the C++ ones; what changes is what flowc writes around them. The
  times below are Flow's over the C++ port's, both built and timed together by
  `tools/flow_check.sh` (interleaved rounds), and the costs of the generated code were found by
  editing a copy of the C that flowc writes. A float literal inside an f32 expression is a C
  `double`, so the ports name their constants as typed `const`s. `for i in 0 to n` with a bound
  known only at run time is emitted twice, ascending and descending: mixer16_x took 1.13 times
  the C++ port's time with fast-math, 0.98 with `step 1`, which every port now gives. flowc
  follows every local array with a call to its memory profiler, dormant unless
  `FLOW_MEM_PROFILE` is set at run time; declared inside the sample loop, the scratch arrays of
  hoa_decoder_x cost a factor of 3.8, so the ports declare them before it. Even there the calls
  change how clang compiles the loop (zita_rev: 278 instructions instead of 209, twice the stack
  reloads): removing them from the generated C takes zita_rev from 1.26 to 1.0 in IEEE, peq10
  from 1.12 to 0.78, frenchbell from 1.08 to 1.00, phaser from 1.01 to 0.89, and moves the 14
  other ports with local arrays by at most 11 % either way (one run each). flowc has no option to
  leave them out, and the ports keep the code flowc writes. A loop that copies one local array into another becomes a
  profiled `memcpy`: tapiir took 1.34 with fast-math (1.01 copying element by element) and
  greyhole 1.11 (1.00 with a `while` loop). flowc 2.0.0 also rejects or miscompiles a few forms
  the ports avoid: the `max` and `min` builtins (undefined), two-dimensional `const` arrays
  (invalid C), an array assigned to an array field, `&=`, a function named `fmin` (replaced by
  `fminf`), and a struct field `array<f32, N>` sized by a named constant (emitted as a pointer):
  the matrices are flattened, and the template parameters of the C++ ports become arguments.

## Requirements

- **onda**: the results were measured with Onda 0.9.4 (processor ABI 7), built from its tag
  (`dbd9ae834`) by `tools/build-onda.sh` (`toolchains/2026-12/bin/onda`); before December 2026,
  with 0.9.2. The [0.9.4 release](https://github.com/onda-lang/onda/releases/tag/0.9.4) is the
  same version from another build; another release with the same ABI also builds, but may
  generate different code. Since
  0.9.3, onda relaxes floating-point arithmetic by default: the strict engine passes
  `--strict-math` when the compiler has it. Use the compiler with its bundled ABI headers. Put `onda` on the `PATH` or set `ONDA=/path/to/onda`.
  Set `ONDA_INCLUDE` if the matching ABI header is installed separately.
  `tools/build-onda.sh` also builds the compiler from an Onda checkout against MacPorts LLVM 21,
  through a "shadow" prefix (`tools/make-llvm-shadow.sh`) limited to AArch64/ARM/X86/WebAssembly,
  because onda's `native/target.cpp` shim initializes every target of the LLVM installation
  (AMDGPU, etc.), which `build.rs` does not link.
  `llvm-objcopy` from LLVM 21 (`/opt/local/libexec/llvm-21/bin`) renames the symbols of the
  strict and fast-math objects, which export the same names.
- **Faust**: `/usr/local/lib/libfaustwithllvm.a` (with libz, libzstd, libxml2,
  libncurses from MacPorts in `/opt/local/lib`), and the libraries of the `../faustlibraries`
  checkout (`FAUSTLIB` in `build.sh`; the results were measured at faustlibraries `cd7555d`).
  Every C++ engine uses `tools/faust-ref` (`FAUST_REF=...` otherwise), Faust 2.98.3, so that the
  results do not follow whatever `faust` is installed. It is not versioned: `tools/build-faust-cert.sh`
  rebuilds it at `e0f4770bd` from `/Users/letz/faust` (`git archive`, the working tree is not
  touched). `BRANCH=... OUT=...` builds another revision under another name, and `CERT_BIN=...` then
  uses it for the ocpp engines. `sr48/`, the
  libraries with `SR = 48000.0` in `platform.lib`, is recreated by `tools/make-sr48.sh`, which
  `build.sh` calls when it is missing.
- **Cmajor** 1.0.3415: `cmaj` in the `PATH` (`CMAJ=...` otherwise), the API headers in
  `/usr/local/include/cmajor` and `/usr/local/include/choc`, and
  `/usr/local/lib/libCmajPerformer.dylib` (`CMAJ_DYLIB=...` otherwise), loaded at run time by
  the `cmaj-jit` engines. Both come from the same build: with another installed Cmajor, point
  `CMAJ` and `CMAJ_DYLIB` at a build of 1.0.3415 (`build/tools/command/cmaj` and
  `build/tools/CmajDLL/libCmajPerformer.dylib` of its checkout).
- **YDSP**: a YUP checkout (`git clone https://github.com/kunitoki/yup ../yup`, or
  `YUP_ROOT=...`), CMake ≥ 3.31 and Ninja. `build.sh` builds `build/_ydsp/libydsp_engine.a` once
  with YUP's own CMake (a few minutes the first time); YUP fetches the missing upstream sources
  of its third-party modules.
- **Flow**: `tools/flowc`, built by `tools/build-flow.sh` from a Flow checkout
  (`git clone https://github.com/flooooooooooow/flow ../flow`, or `FLOW_REPO=...`) at the pinned
  commit 33d1e355, version 2.0.0 (`REV=...` for another; `FLOWC=...` to use another binary). The
  script exports that commit with `git archive` and bootstraps the self-hosted compiler from its
  checked-in C with `cc`, in about a minute. Since 2.0.0, Flow is not open source ("all rights
  reserved"): the compiler is built from its public repository and not redistributed here.
  The `flow-mlir` engine also needs `mlir-opt` and `mlir-translate` of LLVM 22 (`sudo port install
  mlir-22`, or `MLIR_BIN=...`); without them it is left out.
- **Pinned copies**: the results are the `cmajor-1.0.3415@2026-12-onda-pr2` run of the session
  `2026-12-25` (copied from `results/sessions/2026-12-25/`), measured with the compilers pinned in
  `toolchains/cmajor-1.0.3415.env` rather than with the installed ones, which move with other work. To measure them again (Cmajor is checked, not built: `CMAJ` and `CMAJ_DYLIB` name
  a build of 1.0.3415):
  `tools/toolchain.sh cmajor-1.0.3415; SESSION=again RUNS=cmajor-1.0.3415@2026-12-onda-pr2 MOTION=1 ./run_all.sh`.
  The tag `results/2026-12-26` marks this published point, `results/2026-12-23` the previous one (the
  former onda ports, Cmajor 1.0.3209).
  The results before (Faust 2.95.3 and certification-7) are in the commit b82a5c4, and the same
  toolchain measured the same night as 2.98.3 in `results/sessions/faust-2.98.3/results-2026-12/`.

## Usage

```bash
./build.sh zita_rev                  # build/zita_rev/bench
cd build/zita_rev && ./bench ../../dsp/zita_rev.dsp zita_rev 21
```

Output, one line per engine: program, engine, median ns/sample, minimum, median absolute
deviation, maximum and relative RMS difference against `cpp-scal`, finiteness, RMS of the
reference. A Cmajor, YDSP or Flow port that does not compile only drops its engines; so does a missing C++
or Flow port, or a missing `tools/flowc`.

```bash
./run_all.sh                         # the 104 programs in two passes, then the motion pass
```

`run_all.sh` regenerates `results/`, `report/audio-dsl-bench.html` and the README chart. The
second pass compiles the strict C++ variants (Faust, Cmajor, the C++ ports and the C from Flow) with `-ffp-contract=off`, the
"IEEE" columns. A third pass runs the Faust engines with their parameters in motion
(`results/results_motion.tsv`, below); `MOTION=0` skips it, `MOTION_ONLY=1` runs it alone.
`tools/autotune_all.sh` redoes the `fcautotool` election (~6 min). Measure on an
idle machine, on AC power.

```bash
python3 tools/loop_bound.py .          # machine floors of the sample loops -> results/bound.json
python3 report/gen.py .                # then regenerate the report
```

`loop_bound.py` reads the objects left in `build/` by the last pass (the strict ones are the
`-ffp-contract=off` pass) and needs `llvm-objdump` (`OBJDUMP`, MacPorts LLVM 21 by default).
`TOOLCHAIN=faust-2.98.3` reads those of a pinned toolchain, in `build/tc-faust-2.98.3/`.

### Parameters in motion

The main passes keep every control at its default value, the best case for the settled regime
and the call memo of Faust (a smoother that has reached its target, and what depends on it, is
computed once per block; a costly call is made again only when its argument changed). With
`BENCH_MOTION=static|steps|moving`, the harness runs every engine, plus `ocpp-nost`
(`-lang ocpp -nost -nomc`, the same code without the two), and moves the controls of
`dsp/NAME.params` before each block, the same values in every engine:

| scenario | trajectory |
| --- | --- |
| `static` | nothing moves |
| `steps` | 5 % of the range for 1 s (188 blocks), then back, every 2 s |
| `moving` | a raised cosine of the same amplitude, period 2 s: the smoothers never settle |

`dsp/NAME.params` lists the sliders and numerical entries of the Faust program, one per line,
with the name each port gives them: the input endpoint of the Cmajor and YDSP ports, the Onda
parameter (or an element of an array parameter), and the assignment in the C++ and Flow ports,
marked when the port's `update()` must follow. `tools/params_code.py` turns the file into the
code that sets them (C++ and Flow functions, Onda offsets), for `build.sh` and the Linux runner.
Before each block, an engine receives the controls whose value changed, as a host sends them:
the Faust engines in their zones, onda in its parameter block, Cmajor as input events, YDSP as
parameters (applied at the next block), the C++ and Flow ports through the assignments, then one
call of their `update()` when a control needs it. These calls are timed with the block: they are
each engine's control-rate work, which Faust does inside `compute`. An integer entry that the
trajectory cannot move (frenchbell's `strikePosition`: 5 % of 0 to 6 rounds to 0) is left out.
Without `dsp/NAME.params` (a set of pinned ports, `SOURCES=...`), every slider moves and only the
Faust engines run.

The output lines gain three columns: the maximum and relative RMS difference against
`ocpp-nost`, and the number of controls moved. `BENCH_TRACE=FILE` (with `steps`) also writes
the time of each block over a period, to see how many blocks the settled regime takes to come back.
`NOST_OPTS="-nost"` or `"-nomc"` builds the witness without only one of the two.

```bash
MOTION_ONLY=1 ./run_all.sh           # pass 3 alone
cd build/hoa_octo && BENCH_MOTION=steps BENCH_TRACE=trace.tsv ./bench ../../dsp/hoa_octo.dsp hoa_octo
```

The trace of three programs shows when `ocpp` returns to the settled regime after a step: the
first block whose time, and every later one's, stays within 15 % of the settled time. That takes
65 to 95 blocks (0.35 to 0.51 s) on hoa_octo, 66 blocks (0.35 s) on flute, and 35 to 54 blocks
(0.19 to 0.29 s) on autopan. During those blocks, `ocpp` costs as much as the witness on flute
(×0.97). It costs more on hoa_octo (×2.0 to ×2.2) and autopan (×1.2), whose memos split the sine and
cosine of one angle into separate calls, where the witness makes one call to `__sincosf_stret`.

### Comparing compiler versions

The same programs can be measured with other versions of the compilers or of the ports, to tell
a compiler that progresses from a port that was rewritten for speed:

```bash
tools/toolchain.sh 2026-12                 # builds the compilers pinned in toolchains/2026-12.env
TOOLCHAIN=2026-12 tools/autotune_all.sh    # elects best-fm with that faust
SESSION=compilers-2026-12 RUNS="2026-11@2026-11 2026-12@2026-11" ./run_all.sh
```

A run is `TOOLCHAIN@SOURCES`: `toolchains/NAME.env` pins every compiler (Faust revisions, the
LLVM of libfaust, faustlibraries, Onda, YUP, Cmajor, the election), `sources/NAME.env` the git
revision of the ports of each language (on `main` or under a `sources/NAME` tag). The manifest of
a run also records the bench and the machine. A session
measures its runs program by program, writes `results/sessions/SESSION/` and compares the first
and the last run in `report/versions/SESSION/` with charts of the ratio per program
(`report/compare.py` for any other pair). Compare runs that differ on one axis only: the same
sources with two toolchains measure the compilers, the same toolchain with two sources measures
the ports. [`docs/versions/`](docs/versions/README.md) explains each session by the changes of
the compilers and of the ports.

## Files

| File | Role |
| --- | --- |
| `dsp/NAME.dsp`, `.onda`, `.cmajor`, `.ydsp`, `.cpp`, `.flow` | The programs in the four languages, in C++ and in Flow |
| `dsp/common/` | Structures shared by the onda ports (`include`, `import`) |
| `dsp/NAME.params` | The controls of the parameter-motion pass and their name in each port |
| `harness.cpp` | Links the 25 engines, compares their outputs over 4 s, then times interleaved, shuffled rounds; `BENCH_MOTION` moves the parameters |
| `build.sh` | One program: onda objects, Faust, Cmajor and hand-written C++ classes, Flow objects, harness |
| `run_all.sh` | The 104 programs in two passes and the parameter-motion pass, then the report and the chart |
| `tools/ext_dsp.h` | Cmajor, YDSP, hand-written C++ and Flow engines behind the Faust `dsp` interface, with their controls |
| `tools/params_code.py` | From `dsp/NAME.params`, the code that sets the controls of the C++, Flow and Onda ports |
| `tools/build-flow.sh` | Builds `tools/flowc`, the Flow compiler at the pinned commit (not versioned) |
| `tools/flow_abi.flow` | Appended to every Flow port: allocates, prepares and frees its state, gives its channel counts |
| `tools/flow_check.sh`, `tools/flow_check.cpp` | Compares a Flow port with the C++ port it follows (relative RMS, rough timing), for writing a port |
| `tools/cmaj_jit.cpp`, `tools/cmaj_jit.h` | Cmajor LLVM JIT engine (C interface over the Cmajor API) |
| `tools/ydsp/` | YDSP engine: C interface over `yup_dsp_jit`, and the CMake project that builds it as a static library |
| `report/gen.py`, `report/template.html` | Merge the two passes (`results/results.json`) and generate the HTML report |
| `report/readme_chart.py` | The README chart, `report/languages-light.svg` and `report/languages-dark.svg` |
| `tools/faust-cert.sh`, `tools/faust-cert-sr48.sh` | faust of the ocpp engines with the faustlibraries libraries, or with `sr48/` |
| `tools/build-faust-cert.sh`, `tools/make-sr48.sh` | Recreate the generated, unversioned items (`tools/faust-ref`, `sr48/`) |
| `tools/autotune_all.sh` | Elects the options of each program with `fcautotool` |
| `toolchains/NAME.env`, `tools/toolchain.sh` | Pinned compiler versions, and the script that builds them in `toolchains/NAME/` |
| `sources/NAME.env`, `tools/sources.sh` | Pinned port revisions per language, assembled in `build/sources/NAME/dsp/` |
| `report/compare.py` | Compares two runs of a session (`report/versions/`) |
| `docs/versions/` | What changed in the compilers and the ports, session by session |
| `tools/dumpir.cpp` | Writes the LLVM IR of a Faust LLVM factory (`writeDSPFactoryToIRFile`) |
| `tools/ctime.cpp` | Time to create a Faust LLVM factory and an instance |
| `tools/loop_bound.py` | Machine floor of the sample loop of every ahead-of-time engine (`results/bound.json`) |
| `tools/m_latency.c` | Latencies and issue rates of this core, measured for `loop_bound.py` |

## Method notes

- onda fixes the block size (256) and the sample rate (48 kHz) at compile time, and the Cmajor
  JIT gets the sample rate at build time. Faust (`init(48000)`, `compute(256, ...)`), the Cmajor
  C++ class (`initialise(0, 48000)`), YDSP (`prepare(48000, 256)`), the C++ ports
  (`prepare(48000)`) and the Flow ports (`dsp_prepare(s, 48000)`) get it at run time, except
  the fixed-SR Faust builds.
- The Cmajor JIT treats a parameter as a constant when the host never asks for its endpoint's
  handle, which must be done before linking. The harness asks for all of them since the commit
  2a09539 (22 December 2026), as a host that moves them must; the results before it timed programs
  with frozen parameters (tapiir 3.3 ns instead of 7.8, noise 1.5 instead of 4.0, karplus 14.3
  instead of 5.9).
- Cmajor exchanges audio by copies (`setInputFrames`, `advance`, `copyOutputFrames`): they are
  part of its measured time. The other engines process the harness buffers in place.
- clang contracts into FMA by default; the strict columns use the `-ffp-contract=off` pass.
  The onda and YDSP compilers do not contract in strict mode, but 13 onda ports call `fma()`
  explicitly, as the polynomials that Faust writes for sines and tangents do.
- Parameters stay at their defaults in the main tables; the motion pass moves them, by 5 % of
  their range, on one trajectory per scenario. A single block size and a single machine (ARM64,
  128-bit NEON).
- The time of a compiled object can depend on its address. The `ocpp` object of frenchbell
  (2304 bytes) takes 11.4 to 11.9 ns per sample at most addresses, but 17.8 to 30 ns when its
  address modulo 16 KB falls between 14144 and 15103 (in a test program; 14336 to 14848 in
  the bench, on every ocpp engine; measured with certification-7). Moving the input and output buffers does not move that
  window. With the address left to malloc, it changed from one process to the next, and 5 of
  16 runs of frenchbell drew the slow time, while the rounds of each run agreed (MAD < 1 %).
  The harness therefore places every C++ class generated by Faust in its own block aligned on
  16 KB, at the offset `BENCH_PLACE` (default 0; `BENCH_PLACE=malloc` restores the old
  behaviour): the time is then the same in every run, at one arbitrary position, which may be
  a slow one for another program. The other engines keep their own allocation. Results
  measured before this change used malloc's address.
- `zita_rev` ports `re.zita_rev1_stereo(60, f1, f2, t60dc, t60m, 48000)` with delay lengths
  computed for 48 kHz; the onda, Cmajor, YDSP, C++ and Flow versions are not valid at another rate.
