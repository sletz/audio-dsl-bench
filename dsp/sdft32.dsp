import("stdfaust.lib");
// sdft32: a sliding DFT: the lowest 32 bins of a 64-point transform updated every sample, each pole a little
// inside the unit circle. The output is the magnitude of a band of bins under a triangular weight (Jacobsen
// and Lyons 2003).
centre = hslider("centre", 8.0, 0.0, 31.0, 0.003);
width = hslider("width", 4.0, 1.0, 16.0, 0.002);
r = 0.9995;
weight(k) = max(0.0, 1.0 - abs(k - centre)/width);
bin(k, d) = (step ~ (_, _)) : power with {
  c = r*cos(2.0*ma.PI*k/64.0);
  s = r*sin(2.0*ma.PI*k/64.0);
  step(re, im) = c*(re + d) - s*im, s*(re + d) + c*im;
  power(re, im) = weight(k)*(re*re + im*im);
};
process(x) = d <: par(k, 32, bin(k)) :> sqrt : *(0.03125) with { d = x - pow(r, 64)*(x@64); };
