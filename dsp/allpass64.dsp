import("stdfaust.lib");
// allpass64: 64 equal first-order allpass filters in series, which delay low and high frequencies by different
// times (Abel and Smith 2006), mixed with the dry signal. freq is where one section turns the phase by a
// quarter cycle.
freq = hslider("freq", 1000.0, 50.0, 15000.0, 1.0);
mix = hslider("mix", 0.5, 0.0, 1.0, 0.0001);
t = tan(ma.PI*freq/ma.SR);
a = (t - 1.0)/(t + 1.0);
ap = (step ~ _) : (!, _) with { step(s, x) = x - a*y, y with { y = a*x + s; }; };
process(x) = x*(1.0 - mix) + mix*(x : seq(i, 64, ap));
