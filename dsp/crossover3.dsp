import("stdfaust.lib");
// crossover3: a three-band crossover of fourth-order Linkwitz-Riley filters with an allpass that keeps the
// bands in phase. It has seven state-variable sections. Faust's fi.crossover3LR4.
low = hslider("low", 300.0, 50.0, 1000.0, 0.1);
high = hslider("high", 3000.0, 1000.0, 12000.0, 1.0);
process = fi.crossover3LR4(low, high);
