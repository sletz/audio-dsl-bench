import("stdfaust.lib");
// fdn16: a feedback delay network after Jot and Chaigne 1991: sixteen lines of prime length, a gain and a one-
// pole lowpass on each that set the decay, and a Householder feedback matrix.
decay = hslider("decay", 2.0, 0.1, 10.0, 0.001);
damp = hslider("damp", 0.3, 0.0, 0.95, 9e-05);
mix = hslider("mix", 0.4, 0.0, 1.0, 0.0001);
L(i) = ba.take(i + 1, (1013, 1103, 1193, 1291, 1399, 1499, 1601, 1709, 1823, 1931, 2053, 2179, 2309, 2447, 2591, 2741));
g(i) = pow(10.0, -3.0*L(i)/(decay*ma.SR));
absorb(i) = *(g(i)*(1.0 - damp)) : + ~ *(damp);
householder = si.bus(16) <: (si.bus(16), (si.bus(16) :> *(-0.125) <: si.bus(16))) :> si.bus(16);
lines = (si.bus(16), (_ <: si.bus(16))) :> par(i, 16, @(L(i) - 1));
sides = par(i, 8, (_, _)) :> (*(0.25), *(0.25));
process(x) = x : (lines ~ (par(i, 16, absorb(i)) : householder)) : sides : (out, out) with { out(y) = x*(1.0 - mix) + mix*y; };
