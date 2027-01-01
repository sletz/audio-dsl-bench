import("stdfaust.lib");
// saw_blep: a sawtooth whose step is rounded by a two-sample polynomial (PolyBLEP), then a one-pole lowpass.
freq = hslider("freq", 220.0, 20.0, 4000.0, 0.4);
cutoff = hslider("cutoff", 4000.0, 50.0, 15000.0, 1.0);
inc = freq/ma.SR;
a = 1.0 - exp(-2.0*ma.PI*cutoff/ma.SR);
wrap(x) = x - floor(x);
ph = (+(inc) : wrap) ~ _;
u1 = ph/inc;
u2 = (ph - 1.0)/inc;
blep = select2(ph < inc, select2(ph > 1.0 - inc, 0.0, u2*u2 + 2.0*u2 + 1.0), 2.0*u1 - u1*u1 - 1.0);
saw = 2.0*ph - 1.0 - blep;
process = a*saw : + ~ *(1.0 - a) : *(0.5);
