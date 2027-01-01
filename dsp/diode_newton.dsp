import("stdfaust.lib");
// diode_newton: the diode clipper of a distortion pedal, a resistor into a capacitor and two diodes: backward
// Euler, with the implicit equation solved by eight Newton steps a sample. Source: Yeh, Abel and Smith 2007.
drive = hslider("drive", 8.0, 0.5, 30.0, 0.003);
cutoff = hslider("cutoff", 7200.0, 500.0, 15000.0, 1.0);
level = hslider("level", 1.0, 0.0, 2.0, 0.0002);
vt = 0.0453;
sat = 2.0*2200.0*2.52e-9;
k = 2.0*ma.PI*cutoff/ma.SR;
clip(vi) = loop ~ _ with {
  loop(v1) = v1 : seq(i, 8, newton) with {
    newton(v) = max(-0.7, min(0.7, v - f/df)) with {
      e = exp(v/vt);
      r = 1.0/e;
      f = v - v1 + k*(v - vi + 0.5*sat*(e - r));
      df = 1.0 + k*(1.0 + 0.5*sat/vt*(e + r));
    };
  };
};
process = *(drive) : clip : *(level);
