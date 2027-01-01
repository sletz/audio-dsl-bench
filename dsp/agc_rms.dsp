import("stdfaust.lib");
// agc_rms: automatic gain: the level over a sliding RMS window sets a gain, limited and smoothed, that brings
// the signal to a target. Source: textbook; the window is a running sum of squares in wrapping 32-bit
// integers, which does not drift.
target = hslider("target", -18.0, -40.0, 0.0, 0.004);
window = hslider("window", 0.05, 0.005, 0.15, 1e-05);
limit = hslider("limit", 24.0, 0.0, 40.0, 0.004);
speed = hslider("speed", 0.2, 0.01, 2.0, 0.0002);
len = max(1, min(8191, int(window*ma.SR)));
total = (_ <: * : min(1.0) : *(262144.0) : int) : (+ ~ _);
rms(x) = sqrt(float(s - (s@len))/(262144.0*len)) with { s = total(x); };
want(x) = min(ba.db2linear(limit), ba.db2linear(target)/max(1e-6, rms(x)));
process(x) = x*(want(x) : si.smooth(ba.tau2pole(speed)));
