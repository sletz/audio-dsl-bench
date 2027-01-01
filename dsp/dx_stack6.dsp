import("stdfaust.lib");
// dx_stack6: a six-operator phase modulation voice in the layout of DX7 algorithm 1: operator 2 modulates 1,
// and 6, 5 and 4 in series modulate 3. Operator 6 feeds back the mean of its last two outputs. Every operator
// has a decaying envelope, restarted by a counter. After Chowning 1973.
freq = hslider("freq", 110.0, 30.0, 1000.0, 0.1);
index = hslider("index", 1.5, 0.0, 4.0, 0.0004);
feedback = hslider("feedback", 0.6, 0.0, 1.0, 0.0001);
decay = hslider("decay", 0.5, 0.05, 3.0, 0.0003);
rate = hslider("rate", 3.0, 0.5, 10.0, 0.0009);
ratio(k) = ba.take(k + 1, (1.0, 2.0, 1.003, 3.0, 0.998, 7.0));
speed(k) = ba.take(k + 1, (1.0, 2.5, 0.7, 2.0, 3.0, 5.0));
wrap(x) = x - floor(x);
ph(k) = (+(freq*(ratio(k)/ma.SR)) : wrap) ~ _;
period = int(ma.SR/rate);
count = (+(1) : \(c).(select2(c >= period, c, 0))) ~ _;
env(k) = (*(exp(-6.9077554*(speed(k)/(decay*ma.SR)))) : \(e).(select2(count == 1, e, 1.0))) ~ _;
op(k, m) = sin(2.0*ma.PI*ph(k) + m)*env(k);
op6 = (\(y).(op(5, feedback*0.5*(y + y')))) ~ _;
stack = op6*index : op(4) : *(index) : op(3) : *(index) : op(2);
process = (op(0, op(1, 0.0)*index) + stack)*0.25;
