import("stdfaust.lib");
// expander: a downward expander: the sliding maximum of the level over the hold time, an attack and release
// one-pole, a gain computer with a 6 dB knee and a 40 dB range. Source: co.expander_N_chan of Faust's
// compressors.lib, one channel.
threshold = hslider("threshold", -4.0, -60.0, 0.0, 0.006);
strength = hslider("strength", 2.0, 0.1, 10.0, 0.001);
attack = hslider("attack", 0.005, 0.0005, 0.1, 1e-05);
hold = hslider("hold", 0.01, 0.001, 0.08, 8e-06);
release = hslider("release", 0.1, 0.005, 1.0, 0.0001);
process = co.expander_N_chan(strength, threshold, 40, attack, hold, release, 6, 0, 0, _, 4095, 1);
