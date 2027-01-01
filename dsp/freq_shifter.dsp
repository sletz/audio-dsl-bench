import("stdfaust.lib");
// freq_shifter: a single-sideband frequency shifter: two chains of four second-order allpasses give a pair of
// signals a quarter cycle apart, which a sine and a cosine move up by shift.
shift = hslider("shift", 100.0, 0.0, 2000.0, 0.2);
mix = hslider("mix", 1.0, 0.0, 1.0, 0.0001);
c(k) = ba.take(k + 1, (0.479400866, 0.876218494, 0.97659759, 0.997499256, 0.161758498, 0.733028932, 0.9453497, 0.990599157));
ap(k, x) = y ~ _ with { y(fb) = c(k)*(x + fb') - x''; };
inphase(x) = x : ap(0) : ap(1) : ap(2) : ap(3);
quarter(x) = x : ap(4) : ap(5) : ap(6) : ap(7);
wrap(x) = x - floor(x);
ph = (+(shift/ma.SR) : wrap) ~ _;
process(x) = x*(1.0 - mix) + mix*(inphase(x)'*cos(2.0*ma.PI*ph) - quarter(x)*sin(2.0*ma.PI*ph));
