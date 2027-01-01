import("stdfaust.lib");
// sync_saw: a sawtooth restarted by a second, slower oscillator (hard sync). The step where the sawtooth wraps
// and the step where it is restarted are both rounded by PolyBLEP, which costs one sample of delay. After
// Valimaki and Huovilainen 2007.
freq = hslider("freq", 110.0, 20.0, 1000.0, 0.1);
ratio = hslider("ratio", 2.7, 1.0, 8.0, 0.0007);
im = freq/ma.SR;
is = im*ratio;
before(t, h) = 0.5*h*t*t;
after(t, h) = 0.5*h*(1.0 - t)*(1.0 - t);
step(m0, s0) = m, s, early, late with {
  m1 = m0 + im;
  sync = m1 >= 1.0;
  m = select2(sync, m1, m1 - 1.0);
  t = select2(sync, 0.0, m/im);
  s1 = s0 + is*(1.0 - t);
  over = s1 >= 1.0;
  s2 = select2(over, s1, s1 - 1.0);
  tw = t + s2/is;
  s = select2(sync, s2, is*t);
  hw = select2(over, 0.0, 2.0);
  hs = select2(sync, 0.0, 2.0*s2);
  early = before(tw, hw) + before(t, hs);
  late = after(tw, hw) + after(t, hs);
};
osc = step ~ (_, _) : (!, _, _, _);
process = osc : \(s, early, late).((2.0*s - 1.0 + late)' - early) : *(0.5);
