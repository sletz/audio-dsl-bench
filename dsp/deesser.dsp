import("stdfaust.lib");
// deesser: a de-esser: a band-pass at the sibilance frequency drives a compressor whose gain is applied to the
// whole signal. Source: textbook, from fi.svf.bp and co.compression_gain_mono of Faust's libraries.
freq = hslider("freq", 6500.0, 2000.0, 12000.0, 1.0);
threshold = hslider("threshold", -30.0, -60.0, 0.0, 0.006);
ratio = hslider("ratio", 4.0, 1.0, 20.0, 0.002);
release = hslider("release", 0.05, 0.005, 0.5, 5e-05);
process(x) = x * (x : fi.svf.bp(freq, 1.0) : co.compression_gain_mono(ratio, threshold, 0.001, release));
