import("stdfaust.lib");
// bitcrusher: a bit crusher: a counter in whole hertz holds the input at a lower sample rate, and the held
// value is clipped and rounded to a word length that may be fractional. Source: textbook.
rate = hslider("rate", 8000.0, 200.0, 24000.0, 2.0);
bits = hslider("bits", 6.0, 1.0, 16.0, 0.002);
drive = hslider("drive", 1.0, 0.1, 10.0, 0.001);
mix = hslider("mix", 1.0, 0.0, 1.0, 0.0001);
hz = int(rate);
full = int(ma.SR);
next(p) = select2(p + hz >= full, p + hz, p + hz - full);
ph = next ~ _;
tick = ph' + hz >= full;
steps = pow(2.0, bits - 1.0);
crush(x) = floor(max(-1.0, min(1.0, drive*x))*steps + 0.5)*(1.0/steps);
process(x) = x*(1.0 - mix) + mix*crush(x : ba.sAndH(tick));
