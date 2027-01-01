import("stdfaust.lib");
// pwm_blamp: a pulse whose width is moved by a sine, both edges rounded by PolyBLEP, mixed with a triangle
// whose two corners are rounded by PolyBLAMP. After Esqueda, Valimaki and Bilbao 2016.
freq = hslider("freq", 220.0, 20.0, 4000.0, 0.4);
width = hslider("width", 0.5, 0.1, 0.9, 8e-05);
depth = hslider("depth", 0.3, 0.0, 0.4, 4e-05);
rate = hslider("rate", 0.7, 0.05, 10.0, 0.001);
mix = hslider("mix", 0.5, 0.0, 1.0, 0.0001);
wrap(x) = x - floor(x);
phasor(d) = (+(d) : wrap) ~ _;
inc = freq/ma.SR;
after(p) = 1.0 - p/inc;
before(p) = 1.0 + (p - 1.0)/inc;
blep(p) = select2(p < inc, select2(p > 1.0 - inc, 0.0, before(p)*before(p)), 0.0 - after(p)*after(p));
blamp(p) = select2(p < inc, select2(p > 1.0 - inc, 0.0, before(p)*before(p)*before(p)), after(p)*after(p)*after(p));
ph = phasor(inc);
w = max(0.05, min(0.95, width + depth*sin(2.0*ma.PI*phasor(rate/ma.SR))));
fall = wrap(ph + 1.0 - w);
half = wrap(ph + 0.5);
pulse = 2.0*(fall - ph) + 2.0*w - 1.0 + blep(ph) - blep(fall);
tri = 1.0 - 4.0*abs(ph - 0.5) + (4.0/3.0)*inc*(blamp(ph) - blamp(half));
process = (pulse*(1.0 - mix) + tri*mix)*0.5;
