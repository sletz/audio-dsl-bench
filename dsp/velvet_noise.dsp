import("stdfaust.lib");
// velvet_noise: velvet noise, no.velvet_noise: one impulse of random sign in every period, at a place drawn
// when the period starts. The period is the library's 54-bit integer phase. After Karjalainen and Jarvelainen
// 2007.
density = hslider("density", 2000.0, 100.0, 8000.0, 0.8);
gain = hslider("gain", 0.5, 0.0, 1.0, 0.0001);
process = no.velvet_noise(gain, density);
