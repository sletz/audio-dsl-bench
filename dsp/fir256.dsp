import("stdfaust.lib");
// fir256: a direct convolution with 256 fixed taps, a decaying cosine that stands for a short loudspeaker
// response, mixed with the dry signal.
gain = hslider("gain", 1.0, 0.0, 4.0, 0.0004);
mix = hslider("mix", 0.8, 0.0, 1.0, 0.0001);
c(i) = 0.2*exp(-0.015*i)*cos(0.2*i);
fir = _ <: sum(i, 256, c(i)*@(i));
process(x) = x*(1.0 - mix) + mix*gain*fir(x);
