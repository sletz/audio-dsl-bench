import("stdfaust.lib");
// wavefolder: the Buchla 259 timbre circuit up to 5.4 V, the range in which four of its folding cells conduct:
// four dead-zone stages in parallel with the input, then the circuit's one-pole lowpass. Source: Esqueda et
// al. 2017, without the antialiasing.
timbre = hslider("timbre", 8.0, 0.5, 20.0, 0.002);
symmetry = hslider("symmetry", 0.3, -2.0, 2.0, 0.0004);
tone = hslider("tone", 1330.0, 200.0, 12000.0, 1.0);
level = hslider("level", 0.5, 0.0, 1.0, 0.0001);
cell(g, th, a) = g*max(0.0, a - th);
fold(v) = select2(v < 0.0, y, 0.0 - y) with {
  a = abs(v);
  y = 5.0*a - 12.0*cell(0.8333, 0.6, a) + 17.647*cell(0.5743, 1.8, a) - 27.777*cell(0.3768, 2.994, a) + 36.363*cell(0.2673, 4.08, a);
};
k = 1.0 - exp(-2.0*ma.PI*tone/ma.SR);
process(x) = timbre*x + symmetry : max(-5.4) : min(5.4) : fold : *(k) : + ~ *(1.0 - k) : *(level);
