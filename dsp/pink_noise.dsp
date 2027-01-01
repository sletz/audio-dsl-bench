import("stdfaust.lib");
// pink_noise: white noise from a linear congruential generator through the third-order 1/f filter of
// no.pink_noise. color fades from the white noise to the pink.
color = hslider("color", 1.0, 0.0, 1.0, 0.0001);
gain = hslider("gain", 1.0, 0.0, 4.0, 0.0004);
process = (no.pink_noise*color + no.noise*(1.0 - color))*gain;
