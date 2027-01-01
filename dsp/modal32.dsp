import("stdfaust.lib");
// modal32: a struck bar as 32 two-pole resonators in parallel, with stretched partials and a decay that
// shortens with the partial's number. The input excites every mode.
freq = hslider("freq", 110.0, 40.0, 400.0, 0.04);
decay = hslider("decay", 1.0, 0.05, 8.0, 0.0008);
stretch = hslider("stretch", 0.0005, 0.0, 0.001, 1e-07);
mode(k) = *(g) : (step ~ (_, _)) : (_, !) with {
  m = k + 1.0;
  w = 2.0*ma.PI*freq*m*sqrt(1.0 + stretch*m*m)/ma.SR;
  r = exp(-6.9077554*(1.0 + 0.1*m)/(decay*ma.SR));
  a1 = 2.0*r*cos(w);
  a2 = r*r;
  g = sin(w)/m;
  step(y1, y2, x) = x + a1*y1 - a2*y2, y1;
};
process = _ <: par(k, 32, mode(k)) :> *(0.02);
