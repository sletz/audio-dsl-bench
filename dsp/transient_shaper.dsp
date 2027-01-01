import("stdfaust.lib");
// transient_shaper: a transient shaper: the gain in dB follows the ratio of a fast to a slow envelope, one
// pair that differs in attack and one that differs in release. Source: the differential envelopes of the SPL
// Transient Designer.
attack = hslider("attack", 0.5, -1.0, 1.0, 0.0002);
sustain = hslider("sustain", -0.3, -1.0, 1.0, 0.0002);
speed = hslider("speed", 0.02, 0.005, 0.1, 1e-05);
gain = hslider("gain", 0.0, -24.0, 12.0, 0.004);
ratio(a, b) = ba.linear2db((a + 1e-6)/(b + 1e-6));
shape(x) = ratio(fast, late)*attack + ratio(long, fast)*sustain with {
  fast = an.amp_follower_ar(0.001, 0.05, x);
  late = an.amp_follower_ar(speed, 0.05, x);
  long = an.amp_follower_ar(0.001, 0.5, x);
};
process(x) = x*ba.db2linear(max(-24.0, min(24.0, shape(x))) + gain);
