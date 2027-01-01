import("stdfaust.lib");
// conv1k: a direct convolution with a fixed response of 1024 points, a decaying noise made by an integer
// formula. Textbook form.
gain = hslider("gain", 0.3, 0.0, 1.0, 0.0001);
mix = hslider("mix", 0.5, 0.0, 1.0, 0.0001);
h(i) = (((i*i*i + 37*i + 11) % 1021)/510.0 - 1.0)*exp(-0.005*i);
conv(x) = sum(i, 1024, h(i)*(x@i));
process(x) = x*(1.0 - mix) + (mix*gain)*conv(x);
