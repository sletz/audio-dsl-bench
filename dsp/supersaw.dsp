import("stdfaust.lib");
// supersaw: seven sawtooths a little apart in pitch, each with its step rounded by PolyBLEP, mixed to one
// output.
freq = hslider("freq", 110.0, 20.0, 1000.0, 0.1);
detune = hslider("detune", 0.01, 0.0, 0.05, 5e-06);
wrap(x) = x - floor(x);
voice(k) = 2.0*ph - 1.0 - blep with {
  inc = freq*(1.0 + detune*((k - 3.0)/3.0))/ma.SR;
  ph = (+(inc) : wrap) ~ _;
  u1 = ph/inc;
  u2 = (ph - 1.0)/inc;
  blep = select2(ph < inc, select2(ph > 1.0 - inc, 0.0, u2*u2 + 2.0*u2 + 1.0), 2.0*u1 - u1*u1 - 1.0);
};
process = sum(k, 7, voice(k)) * 0.125;
