import("stdfaust.lib");
// leslie: a rotary speaker after Smith, Serafin, Abel and Berners 2002: a second-order crossover, a horn and a
// drum that reach their speed at a constant acceleration each, and for each of two microphones a moving delay
// and a level per rotor.
speed = hslider("speed", 6.0, 0.5, 8.0, 0.0008);
crossover = hslider("crossover", 800.0, 300.0, 2000.0, 0.2);
doppler = hslider("doppler", 0.8, 0.0, 1.0, 0.0001);
tremolo = hslider("tremolo", 0.5, 0.0, 1.0, 0.0001);
wrap(x) = x - floor(x);
ms = 0.001*ma.SR;
g = tan(ma.PI*crossover/ma.SR);
a1 = 1.0/(1.0 + g*(g + 2.0));
a2 = g*a1;
split(x) = (step ~ (_, _)) : (!, !, _, _) with {
  step(s1, s2) = 2.0*b - s1, 2.0*l - s2, l, x - 2.0*b - l with { b = a1*s1 + a2*(x - s2); l = s2 + g*b; };
};
turn(rate, pull) = ph with {
  sp = (\(v).(v + max(0.0 - pull, min(pull, rate - v)))) ~ _;
  ph = (\(p).(wrap(p + sp*(1.0/ma.SR)))) ~ _;
};
mic(swing, c, x) = ((x@id)*(1.0 - fr) + (x@(id + 1))*fr)*(1.0 - tremolo*(0.5 + 0.5*c)) with {
  d = (0.6 + swing*c)*ms;
  id = int(max(0.0, min(1000.0, d)));
  fr = d - float(id);
};
rotor(swing, ph, x) = mic(swing, cos(2.0*ma.PI*ph), x), mic(swing, sin(2.0*ma.PI*ph), x);
drum = rotor(0.2*doppler, turn(0.85*speed, 2.0/ma.SR));
horn = rotor(0.5*doppler, turn(speed, 8.0/ma.SR));
process(x) = split(x) : (drum, horn) :> (_, _);
