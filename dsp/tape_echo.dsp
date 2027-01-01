import("stdfaust.lib");
// tape_echo: a tape echo: a long delay whose length wavers with a slow sine, a one-pole lowpass and a tanh in
// the feedback path.
time = hslider("time", 300.0, 20.0, 1000.0, 0.1);
feedback = hslider("feedback", 0.5, 0.0, 0.95, 9e-05);
tone = hslider("tone", 3000.0, 200.0, 12000.0, 1.0);
wow = hslider("wow", 0.5, 0.0, 3.0, 0.0003);
mix = hslider("mix", 0.5, 0.0, 1.0, 0.0001);
wrap(x) = x - floor(x);
ph = (+(0.8/ma.SR) : wrap) ~ _;
k = 1.0 - exp(-2.0*ma.PI*tone/ma.SR);
d = (time + wow*sin(2.0*ma.PI*ph))*0.001*ma.SR;
id = int(max(1.0, min(65000.0, d)));
fr = d - float(id);
rd(v) = (v@(id - 1))*(1.0 - fr) + (v@id)*fr;
lp(x) = (+(k*x)) ~ *(1.0 - k);
echo(x) = (step ~ _) : (!, _) with { step(v) = ma.tanh(x + feedback*y), y with { y = lp(rd(v)); }; };
process(x) = x*(1.0 - mix) + mix*echo(x);
