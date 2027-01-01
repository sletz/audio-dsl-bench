import("stdfaust.lib");
// ladder_zdf: the linear four-pole ladder low-pass filter with its feedback solved without a delay. Faust's
// ve.moogLadder.
cutoff = hslider("cutoff", 0.5, 0.1, 0.95, 8e-05);
q = hslider("q", 8.0, 0.7, 20.0, 0.002);
process = ve.moogLadder(cutoff, q);
