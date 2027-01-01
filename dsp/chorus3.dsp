import("stdfaust.lib");
// chorus3: a stereo chorus: three taps of one delay line, each moved by a sine a third of a cycle from the
// next, read with linear interpolation.
rate = hslider("rate", 0.7, 0.01, 10.0, 0.001);
delay = hslider("delay", 15.0, 5.0, 40.0, 0.004);
depth = hslider("depth", 3.0, 0.0, 5.0, 0.0005);
mix = hslider("mix", 0.5, 0.0, 1.0, 0.0001);
wrap(x) = x - floor(x);
ph = (+(rate/ma.SR) : wrap) ~ _;
tap(k, x) = (x@id)*(1.0 - fr) + (x@(id + 1))*fr with {
  d = (delay + depth*sin(2.0*ma.PI*(ph + k/3.0)))*0.001*ma.SR;
  id = int(max(0.0, min(4000.0, d)));
  fr = d - float(id);
};
process(x) = x*(1.0 - mix) + mix*(tap(0, x) + 0.5*tap(1, x)), x*(1.0 - mix) + mix*(tap(2, x) + 0.5*tap(1, x));
