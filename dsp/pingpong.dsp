import("stdfaust.lib");
// pingpong: a stereo ping-pong delay: each channel's line is fed by its own input and by the other channel's
// echo, which passes a one-pole lowpass. Textbook form.
time = hslider("time", 250.0, 10.0, 1000.0, 0.1);
feedback = hslider("feedback", 0.5, 0.0, 0.95, 9e-05);
tone = hslider("tone", 4000.0, 200.0, 15000.0, 1.0);
mix = hslider("mix", 0.5, 0.0, 1.0, 0.0001);
k = 1.0 - exp(-2.0*ma.PI*tone/ma.SR);
n = int(max(1.0, min(65535.0, time*(0.001*ma.SR) + 0.5)));
lp(x) = (+(k*x)) ~ *(1.0 - k);
echo(l, r) = (step ~ (_, _)) : (!, !, _, _) with {
  step(vl, vr) = l + feedback*yr, r + feedback*yl, yl, yr with { yl = lp(vl@(n - 1)); yr = lp(vr@(n - 1)); };
};
process(l, r) = echo(l, r) : (out(l), out(r)) with { out(x, y) = x*(1.0 - mix) + mix*y; };
