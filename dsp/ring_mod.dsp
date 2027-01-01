import("stdfaust.lib");
// ring_mod: a ring modulator: the input times a sine carrier, mixed with the input. Textbook form.
freq = hslider("freq", 440.0, 1.0, 5000.0, 0.5);
mix = hslider("mix", 0.8, 0.0, 1.0, 0.0001);
wrap(x) = x - floor(x);
ph = (+(freq*(1.0/ma.SR)) : wrap) ~ _;
process(x) = x*(1.0 - mix) + mix*(x*sin(2.0*ma.PI*ph));
