import("stdfaust.lib");
// limiter: a stereo lookahead limiter: a peak follower on the louder channel, a smoothed gain, and both
// channels delayed by 64 samples.
threshold = hslider("threshold", 0.2, 0.01, 1.0, 0.0001);
attack = hslider("attack", 0.0005, 0.0001, 0.01, 1e-06);
release = hslider("release", 0.1, 0.01, 1.0, 0.0001);
rel = exp(-1.0/(release*ma.SR));
att = 1.0 - exp(-1.0/(attack*ma.SR));
env(x) = (\(e).(max(x, e*rel))) ~ _;
target(x) = min(1.0, threshold/max(1e-9, env(x)));
smooth(t) = (+(att*t)) ~ *(1.0 - att);
process(l, r) = (l@64)*g, (r@64)*g with { g = smooth(target(max(abs(l), abs(r)))); };
