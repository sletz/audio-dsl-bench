import("stdfaust.lib");
// spring: a spring reverberator after Abel, Berners, Costello and Smith 2006: a feedback delay of 47 ms whose
// loop holds 32 allpasses stretched to four samples, which spread the echoes into chirps, and a one-pole
// lowpass.
dispersion = hslider("dispersion", 0.6, 0.1, 0.8, 7e-05);
feedback = hslider("feedback", 0.6, 0.0, 0.9, 9e-05);
tone = hslider("tone", 4000.0, 500.0, 10000.0, 0.9);
mix = hslider("mix", 0.5, 0.0, 1.0, 0.0001);
k = 1.0 - exp(-2.0*ma.PI*tone/ma.SR);
n = int(max(1.0, min(16383.0, 0.046875*ma.SR)));
lp(x) = (+(k*x)) ~ *(1.0 - k);
coil = seq(i, 32, fi.allpass_comb(4, 4, dispersion));
echo(x) = (step ~ _) : (!, _) with { step(v) = x - feedback*y, y with { y = lp(coil(v@(n - 1))); }; };
process(x) = x*(1.0 - mix) + mix*echo(x);
