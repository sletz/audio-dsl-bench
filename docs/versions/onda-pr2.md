# Onda ports of PR #2

Session `onda-pr2`, 16 December 2026, Apple M5.
[PR #2](https://github.com/sletz/audio-dsl-bench/pull/2) (vitreo12, "Improve Onda code and
record Linux benchmarks", head `7fa7df8d5`, tag `sources/onda-pr2`) rewrites the 42 Onda ports,
adds `dsp/common/` and ten `*_explicit_loops.onda` variants, and aligns `fdn8` on Faust's dense
Hadamard mix (`ef54662`). Its author measured it with Onda 0.9.3 on x86-64. It touches no
other language.

Three runs, alternated program by program:

| run | compilers | Onda ports |
| --- | --- | --- |
| `2026-12@2026-11` | December (Onda 0.9.4) | November |
| `2026-11@onda-pr2` | November (Onda 0.9.2) | PR #2 |
| `2026-12@onda-pr2` | December (Onda 0.9.4) | PR #2 |

Comparisons:
[port effect](../../report/versions/onda-pr2/2026-12@2026-11-vs-2026-12@onda-pr2.html),
[compiler effect on the new ports](../../report/versions/onda-pr2/2026-11@onda-pr2-vs-2026-12@onda-pr2.html).

## Result

| | best Onda engine | `onda` (strict) | `onda-fm` |
| --- | --- | --- | --- |
| **port effect** (fixed compiler, Onda 0.9.4) | **0.792** (21 / 14 / 3) | 0.780 | 0.771 |
| **compiler effect** 0.9.2 → 0.9.4 (PR ports) | **0.999** (1 / 37 / 0) | 1.003 | 1.001 |
| compiler effect 0.9.2 → 0.9.4 (November ports, session `compilers-2026-12`) | 0.998 (0 / 38 / 0) | 0.999 | 0.998 |

All of Onda's progress over this period comes from the rewritten ports; the compiler brings
none, on the old ports as on the new ones. The other languages, where nothing changes in the
port comparison, stay within ±0.3 % (controls).

![Onda, port effect](../../report/versions/onda-pr2/2026-12@2026-11-vs-2026-12@onda-pr2-onda.svg)

The differences to the `cpp-scal` reference do not move (`fdn8` 3.9e-7, `clarinet` 6.8e-6,
`additive64` 7.3e-4): the new ports compute the same thing.

## What the rewrites do

Ratio PR / November, `onda` strict and `onda-fm`:

- **A compiler's work, done by hand in the port.**
  - `autopan` (×0.29 / ×0.14): the port tests whether the smoothed phase has settled
    (`phase_settled`) and moves `cos`/`sin` out of the loop, which Faust 2.97 does on its own
    with its *settled regime* and call memo; it also skips the `tanh` when `shape` is 0, its
    default value.
  - `pitch_shifter` (×0.19 / ×0.15): the `fmod` of the read position becomes at most two
    subtractions, like Faust 2.97's `faustfmod` (`a70ba72ac`).
  - `fdn8` (×0.32 / ×0.37): the signs of the Hadamard matrix are computed at compile time
    (`const def`) and the lines stored in a single array.
- Then: `frenchbell` ×0.47, `zita_rev` ×0.51 / ×0.49, `flute` ×0.54 / ×0.50, `fir32c` ×0.56,
  `hoa_decoder` ×0.61, `hoa_octo` ×0.88 / ×0.55, `noise_gate` ×0.90 / ×0.56.
- Slower: `clarinet` ×1.75 / ×1.55, `additive64` ×1.24 / ×1.61 (the 64 partials stored in an
  array before being summed), `violin` in fast-math ×1.10.

## What this means for the comparison of languages

Part of these gains does not come from a better writing of the same algorithm, but from work
that the Faust compiler does on its own and that the Onda port reproduces by hand (*settled
regime*, call memo, `fmod` without a call), and part exploits the default values of the
parameters, fixed during the whole measurement (`autopan`). Measured with fixed parameters,
both give the best case. This is an argument for also measuring with moving parameters
(`docs/param-motion.md`), for every language: that is where what a compiler can do separates
from what a port assumes about its inputs.

The `*_explicit_loops.onda` variants (the PR's `onda-block` engine) are not measured here: the
harness of `main` only knows `onda` and `onda-fm`.
