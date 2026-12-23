# The certification-7 branch

Until 23 December 2026 the `ocpp*` and `best*` engines of the main results came from the
`master-dev-certification-7` branch of Faust, since merged into master-dev. This page keeps what the
README said of its successive commits: cert-4 and cert-7 are the certification branches 4 and 7.
The comparison with Faust 2.98.3, which replaced it, is in [faust-2.98.3.md](faust-2.98.3.md).

The certification-7
faust compiles all 38 programs, the violin and the flute included, which the certification-4
branch rejected (its interval analysis could not bound the `de.fdelay4` index). At equal build,
cert-7 and cert-4 are level on average (geometric means within 2 %), with large moves on single
programs in both directions (peq10 `ocpp-fm` 2.3 times faster, distortion `ocpp48` IEEE 1.8 times
slower). From commit 06dd38660 to 7db0ae9cd of the branch (integer narrowing, common sub-sums
factored before the sums of products), the cert-7 engines are level on average (geometric means
×1.01 to ×1.05, the untouched engines within 1 %), with gains on the physical models: karplus
1.4 to 1.7 times faster on every cert-7 engine (`ocpp` IEEE 7.9 to 6.0 ns, `ocpp48` 7.7 to 4.9),
the clarinet and the flute 1.1 to 1.2 times, the violin up to 1.3 times; fcautotool changes its pick
on 11 programs, mostly near-ties. The floors of `tools/loop_bound.py` are the same, in cycles,
for every program. From 7db0ae9cd to 7db73ba19 (the settled regime, on by default: the smoothers
and what depends on them computed once per block while they are all settled; a costly call made
again only when an argument changed; long FIRs in partial sums; `fmod` without its call when the
dividend lies in [0, 2w)), the cert-7 engines are 1.2 to 1.4 times faster on average (geometric
means ×0.72 to ×0.82, the untouched engines within 1 %). The settled regime and the call memo give
the large gains, on the programs that smooth their parameters: hoa_octo `ocpp-fm` 15.9 to
0.72 ns (the `cosf` of its smoothed angles), the flute 17.7 to 4.0, virtual_analog and distortion
about 2 times. The benchmark holds its parameters constant, the steady state that these favour.
`fmod` without its call makes pitch_shifter 5 times faster (8.8 to 1.7 ns), and the partial sums
make the FIRs 4 times faster with fast-math (fir32c `ocpp-fm` 4.0 to 0.95 ns), not in strict
mode. fcautotool changes its pick on 20 programs. Some
ocpp sample loops are now printed twice, settled and not, and `tools/loop_bound.py` no longer
analyses them (crybaby, dattorro, moog_vcf, the fir32 picks); the clock it measures went from
4.31 to 4.59 GHz, which raises every ratio to the floor by 6 %.
