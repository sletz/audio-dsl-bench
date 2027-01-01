import("stdfaust.lib");
// elliptic6: a sixth-order elliptic low-pass filter: three second-order sections with trapezoidal integrators
// in series, then a gain. Faust's fi.lowpass6e.
freq = hslider("freq", 2000.0, 50.0, 16000.0, 2.0);
gain = hslider("gain", 1.0, 0.0, 2.0, 0.0002);
process = fi.lowpass6e(freq) : *(gain);
