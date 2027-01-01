import("stdfaust.lib");
// cubic_os2: a cubic soft clipper at twice the sample rate: an eight-tap half-band interpolator, the clipper
// on both phases, and the same half-band filter back down.
drive = hslider("drive", 3.0, 0.1, 20.0, 0.002);
level = hslider("level", 0.7, 0.0, 1.0, 0.0001);
h(j) = ba.take(j + 1, (-0.01, 0.045, -0.15, 0.615, 0.615, -0.15, 0.045, -0.01));
fir(x) = sum(j, 8, h(j)*(x@j));
shape(x) = u - u*u*u*(1.0/3.0) with { u = max(-1.0, min(1.0, drive*x)); };
process(x) = ((shape(fir(x))@4) + fir(shape(x@3)))*0.5*level;
