import("stdfaust.lib");
// multiband3: a three-band compressor: a fourth-order Linkwitz-Riley crossover, one compressor a band with
// slower times in the lower bands, and the sum. Source: fi.crossover3LR4 and co.compressor_mono of Faust's
// libraries.
low = hslider("low", 250.0, 80.0, 800.0, 0.07);
high = hslider("high", 2500.0, 1200.0, 10000.0, 0.9);
threshold = hslider("threshold", -30.0, -60.0, 0.0, 0.006);
ratio = hslider("ratio", 3.0, 1.0, 20.0, 0.002);
makeup = hslider("makeup", 6.0, 0.0, 24.0, 0.002);
band(att, rel) = co.compressor_mono(ratio, threshold, att, rel);
process = fi.crossover3LR4(low, high) : band(0.02, 0.2), band(0.01, 0.1), band(0.003, 0.05) :> *(ba.db2linear(makeup));
