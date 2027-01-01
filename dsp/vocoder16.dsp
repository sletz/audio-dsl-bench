import("stdfaust.lib");
// vocoder16: a sixteen-band channel vocoder: matched band-pass filters on the modulator and the carrier, and a
// one-pole envelope of each modulator band that sets the level of the carrier band.
q = hslider("q", 4.0, 1.0, 20.0, 0.002);
follow = hslider("follow", 0.01, 0.001, 0.2, 2e-05);
gain = hslider("gain", 8.0, 0.0, 20.0, 0.002);
fk = 1.0 - exp(-1.0/(follow*ma.SR));
band(k, m, c) = (bp(c)*env(abs(bp(m)))) with {
  w = 2.0*ma.PI*100.0*pow(2.0, 0.4*k)/ma.SR;
  al = sin(w)/(2.0*q);
  b0 = al/(1.0 + al);
  a1 = -2.0*cos(w)/(1.0 + al);
  a2 = (1.0 - al)/(1.0 + al);
  bp(x) = (step ~ (_, _)) : (!, !, _) with {
    step(s1, s2) = s2 - a1*y, 0.0 - b0*x - a2*y, y with { y = b0*x + s1; };
  };
  env(x) = (+(fk*x)) ~ *(1.0 - fk);
};
process(m, c) = sum(k, 16, band(k, m, c))*gain;
