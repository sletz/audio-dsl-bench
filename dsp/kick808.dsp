import("stdfaust.lib");
// kick808: a bass drum retriggered by a counter: sy.kick, a table sine whose pitch and level follow two linear
// ADSR envelopes, through tanh. The attack is fixed at 5 ms and the gate is open for half of each period.
pitch = hslider("pitch", 55.0, 30.0, 120.0, 0.009);
click = hslider("click", 0.1, 0.005, 1.0, 0.0001);
decay = hslider("decay", 0.4, 0.005, 4.0, 0.0004);
drive = hslider("drive", 2.0, 1.0, 10.0, 0.0009);
rate = hslider("rate", 2.0, 0.5, 8.0, 0.0008);
period = int(ma.SR/rate);
count = (+(1) : \(c).(select2(c >= period, c, 0))) ~ _;
process = sy.kick(pitch, click, 0.005, decay, drive, count < int(period/2));
