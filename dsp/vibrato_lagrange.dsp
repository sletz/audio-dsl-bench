import("stdfaust.lib");
// vibrato_lagrange: a vibrato: a delay around 5 ms moved by a sine and read by third-order Lagrange
// interpolation, de.fdelay3 of Faust's libraries.
rate = hslider("rate", 5.0, 0.1, 12.0, 0.001);
depth = hslider("depth", 1.0, 0.0, 4.0, 0.0004);
mix = hslider("mix", 1.0, 0.0, 1.0, 0.0001);
wrap(x) = x - floor(x);
ph = (+(rate*(1.0/ma.SR)) : wrap) ~ _;
d = (5.0 + depth*sin(2.0*ma.PI*ph))*(0.001*ma.SR);
process(x) = x*(1.0 - mix) + mix*de.fdelay3(2044, d, x);
