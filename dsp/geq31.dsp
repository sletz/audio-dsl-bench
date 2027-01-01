import("stdfaust.lib");
// geq31: a graphic equaliser: 31 peaking filters in series at the third-octave centres of ISO 266. Each has
// the transfer function of the RBJ cookbook's peaking filter and is built as a state-variable section, which
// stays accurate in single precision at 20 Hz. The gains in dB lie on two straight lines through low (20 Hz),
// mid (630 Hz) and high (20 kHz). Faust's fi.svf.bell.
low = hslider("low", 4.0, -12.0, 12.0, 0.002);
mid = hslider("mid", -3.0, -12.0, 12.0, 0.002);
high = hslider("high", 5.0, -12.0, 12.0, 0.002);
q = hslider("q", 4.3, 3.0, 8.0, 0.0005);
centre(k) = ba.take(k + 1, (20.0, 25.0, 31.5, 40.0, 50.0, 63.0, 80.0, 100.0, 125.0, 160.0, 200.0, 250.0, 315.0, 400.0, 500.0, 630.0, 800.0, 1000.0, 1250.0, 1600.0, 2000.0, 2500.0, 3150.0, 4000.0, 5000.0, 6300.0, 8000.0, 10000.0, 12500.0, 16000.0, 20000.0));
level(k) = low*max(0.0, 1.0 - p) + mid*(1.0 - abs(p - 1.0)) + high*max(0.0, p - 1.0) with { p = k/15.0; };
process = seq(k, 31, fi.svf.bell(centre(k), q, level(k)));
