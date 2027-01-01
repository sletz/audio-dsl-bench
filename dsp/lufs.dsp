import("stdfaust.lib");
// lufs: a stereo loudness meter: the K-weighting filter on each channel, the mean square over a sliding
// window, and the level of their sum in units of 100 LUFS (an.loudness_meansquare and an.meansquare2lufs of
// Faust's analyzers.lib, after ITU-R BS.1770).
trim = hslider("trim", 0.0, -20.0, 20.0, 0.004);
window = hslider("window", 0.4, 0.05, 0.4, 4e-05);
process = par(i, 2, *(ba.db2linear(trim))) : an.loudness_meansquare(window, 2) : an.meansquare2lufs : *(0.01);
