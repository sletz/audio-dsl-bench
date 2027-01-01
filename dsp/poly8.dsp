import("stdfaust.lib");
// poly8: eight subtractive voices on a fixed chord, started one after another by a counter: a PolyBLEP
// sawtooth, a state-variable lowpass whose tangent coefficient is raised by the envelope, and en.adsr, summed.
freq = hslider("freq", 110.0, 40.0, 440.0, 0.04);
cutoff = hslider("cutoff", 800.0, 60.0, 6000.0, 0.6);
res = hslider("res", 0.6, 0.0, 0.95, 9e-05);
sweep = hslider("sweep", 2.0, 0.0, 4.0, 0.0004);
rate = hslider("rate", 1.0, 0.2, 4.0, 0.0004);
note(v) = ba.take(v + 1, (1.0, 1.5, 2.0, 2.3784142, 2.9966142, 3.5635949, 4.0, 4.4898482));
wrap(x) = x - floor(x);
period = int(ma.SR/rate);
count = (+(1) : \(c).(select2(c >= period, c, 0))) ~ _;
g0 = tan(ma.PI*cutoff/ma.SR);
k = 2.0*(1.0 - res);
voice(v) = svf(saw)*env with {
  place = count + v*int(period/8);
  gate = select2(place >= period, place, place - period) < int(period/2);
  env = en.adsr(0.01, 0.2, 0.6, 0.15, gate);
  inc = freq*(note(v)/ma.SR);
  ph = (+(inc) : wrap) ~ _;
  a = 1.0 - ph/inc;
  b = 1.0 + (ph - 1.0)/inc;
  saw = 2.0*ph - 1.0 - select2(ph < inc, select2(ph > 1.0 - inc, 0.0, b*b), 0.0 - a*a);
  g = g0*(1.0 + sweep*env);
  svf(x) = (tick ~ (_, _)) : (!, !, _) with {
    d = 1.0/(1.0 + g*(g + k)) : min(ma.MAX);
    tick(s1, s2) = 2.0*v1 - s1, 2.0*v2 - s2, v2 with {
      v1 = d*(s1 + g*(x - s2));
      v2 = s2 + g*v1;
    };
  };
};
process = sum(v, 8, voice(v))*0.2;
