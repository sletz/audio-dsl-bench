import("stdfaust.lib");
// granular8: a granulator after Roads 1988: eight overlapping grains read a live buffer. A grain takes its
// place at random, its length and its speed when it starts, is read with linear interpolation and shaped by a
// Hann table.
size = hslider("size", 100.0, 20.0, 500.0, 0.05);
pitch = hslider("pitch", 1.5, 0.5, 2.0, 0.0001);
spread = hslider("spread", 200.0, 0.0, 500.0, 0.05);
mix = hslider("mix", 0.7, 0.0, 1.0, 0.0001);
ms = 0.001*ma.SR;
hop = int(max(1.0, size*(0.125*ms) + 0.5));
count = (\(c).(select2(c + 1 >= hop, c + 1, 0))) ~ _;
start = count == 0;
turn = (\(v).((v + start) & 7)) ~ _;
place = 1.0 + (0.5 + 0.5*no.noise)*(spread*ms) + 8.0*hop*max(0.0, pitch - 1.0);
hann = 0.5 - 0.5*cos(2.0*ma.PI*float(ba.time)/1024.0);
grain(k, x) = ((x@id)*(1.0 - fr) + (x@(id + 1))*fr)*rdtable(1024, hann, int(min(1023.0, age*scale))) with {
  new = start & (turn == k);
  latch(v) = (\(old).(select2(new, old, v))) ~ _;
  age = float((\(a).(select2(new, a + 1, 0))) ~ _);
  scale = latch(128.0/hop);
  d = max(0.0, min(65000.0, latch(place) + age*latch(1.0 - pitch)));
  id = int(d);
  fr = d - float(id);
};
process(x) = x*(1.0 - mix) + (mix*0.5)*sum(k, 8, grain(k, x));
