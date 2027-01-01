import("stdfaust.lib");
// formant5: a voice in the manner of Klatt's parallel synthesizer (1980): an impulse train, each impulse
// shared between its two nearest samples, through five two-pole formant resonators in parallel, moved between
// two vowels.
freq = hslider("freq", 120.0, 50.0, 500.0, 0.04);
vowel = hslider("vowel", 0.3, 0.0, 1.0, 0.0001);
size = hslider("size", 1.0, 0.8, 1.3, 5e-05);
width = hslider("width", 1.0, 0.5, 2.0, 0.0001);
hzA(i) = ba.take(i + 1, (730.0, 1090.0, 2440.0, 3400.0, 4500.0));
hzB(i) = ba.take(i + 1, (270.0, 2290.0, 3010.0, 3700.0, 4600.0));
bw(i) = ba.take(i + 1, (60.0, 90.0, 130.0, 150.0, 200.0));
amp(i) = ba.take(i + 1, (1.0, -0.6, 0.35, -0.2, 0.1));
inc = freq/ma.SR;
pulse = train ~ _ : (!, _, _) : \(early, late).(late' + early) with {
  train(p0) = p, select2(hit, 0.0, p/inc), select2(hit, 0.0, 1.0 - p/inc) with {
    p1 = p0 + inc;
    hit = p1 >= 1.0;
    p = select2(hit, p1, p1 - 1.0);
  };
};
formant(i) = *(a) : (step ~ (_, _)) : (_, !) with {
  f = (hzA(i) + vowel*(hzB(i) - hzA(i)))*size;
  c = exp(-2.0*ma.PI*bw(i)*width/ma.SR);
  b = 2.0*exp(-1.0*ma.PI*bw(i)*width/ma.SR)*cos(2.0*ma.PI*f/ma.SR);
  a = (1.0 - b + c)*amp(i);
  step(y1, y2, x) = x + b*y1 - c*y2, y1;
};
process = pulse <: par(i, 5, formant(i)) :> *(4.0);
