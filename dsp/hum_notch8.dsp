import("stdfaust.lib");
// hum_notch8: eight notch filters in series at the mains frequency and its harmonics. Each has the transfer
// function of the RBJ cookbook's notch and is built as a state-variable section, which stays accurate in
// single precision at 50 Hz. Faust's fi.svf.notch.
freq = hslider("freq", 50.0, 45.0, 65.0, 0.002);
q = hslider("q", 20.0, 2.0, 60.0, 0.006);
process = seq(k, 8, fi.svf.notch(freq*(k + 1), q));
