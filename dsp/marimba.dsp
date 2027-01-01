import("stdfaust.lib");
// marimba: a marimba: filtered noise strikes a bar of 50 modes four times a second, and the bar drives a tube
// made of two delay lines with a lowpass at each end, read by fourth-order Lagrange interpolation (pm.marimba
// of Faust's physmodels.lib).
freq = hslider("freq", 220.0, 60.0, 800.0, 0.07);
position = hslider("position", 2.0, 0.0, 4.0, 0.0004);
cutoff = hslider("cutoff", 7000.0, 500.0, 15000.0, 1.0);
sharpness = hslider("sharpness", 0.25, 0.01, 1.0, 0.0001);
process = pm.marimba(freq, position, cutoff, sharpness, 1.0, ba.pulsen(1, int(ma.SR/4)))*10.0;
