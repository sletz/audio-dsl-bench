import("stdfaust.lib");
// hihat6: a hi-hat in the manner of the TR-808 metal voice: six square waves at its six frequencies,
// fi.resonbp, fi.resonhp at 7 kHz and a decaying envelope restarted by a counter. An edge of a square is
// averaged over the sample in which it falls. The phases count in Hz and wrap at the sample rate, so no
// increment is rounded by a division.
tune = hslider("tune", 1.0, 0.5, 2.0, 0.0001);
tone = hslider("tone", 9000.0, 3000.0, 14000.0, 1.0);
decay = hslider("decay", 0.1, 0.01, 1.0, 0.0001);
rate = hslider("rate", 8.0, 1.0, 20.0, 0.002);
hz(k) = ba.take(k + 1, (205.3, 304.4, 369.6, 522.7, 540.0, 800.0));
square(k) = select2(high, 0.0 - edge, edge) with {
  inc = tune*hz(k);
  p = (+(inc) : \(x).(select2(x >= ma.SR, x, x - ma.SR))) ~ _;
  high = p < 0.5*ma.SR;
  edge = min(1.0, 2.0*(select2(high, p - 0.5*ma.SR, p)/inc) - 1.0);
};
period = int(ma.SR/rate);
count = (+(1) : \(c).(select2(c >= period, c, 0))) ~ _;
env = (*(exp(-6.9077554/(decay*ma.SR))) : \(e).(select2(count == 1, e, 1.0))) ~ _;
process = sum(k, 6, square(k))*0.2 : fi.resonbp(tone, 2.0, 1.0) : fi.resonhp(7000.0, 0.8, 1.0) : *(env);
