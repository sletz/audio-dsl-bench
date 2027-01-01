import("stdfaust.lib");
// early24: early reflections of a room: a one-pole lowpass into one delay line read at 24 places, each with
// its own gain on the left and on the right. The first 18 times and gains are the table in Moorer 1979.
size = hslider("size", 1.0, 0.2, 1.5, 0.0001);
width = hslider("width", 0.8, 0.0, 1.0, 0.0001);
tone = hslider("tone", 8000.0, 500.0, 16000.0, 2.0);
mix = hslider("mix", 0.5, 0.0, 1.0, 0.0001);
t(i) = ba.take(i + 1, (0.0043, 0.0215, 0.0225, 0.0268, 0.027, 0.0298, 0.0458, 0.0485, 0.0572, 0.0587, 0.0595, 0.0612, 0.0707, 0.0708, 0.0726, 0.0741, 0.0753, 0.0797, 0.0846, 0.0891, 0.0923, 0.0968, 0.1012, 0.1061));
g(i) = ba.take(i + 1, (0.841, 0.504, 0.491, 0.379, 0.38, 0.346, 0.289, 0.272, 0.192, 0.193, 0.217, 0.181, 0.18, 0.181, 0.176, 0.142, 0.167, 0.134, 0.121, 0.118, 0.106, 0.099, 0.093, 0.087));
p(i) = ba.take(i + 1, (-0.3, 0.7, -0.8, 0.5, -0.5, 0.9, -0.9, 0.2, -0.6, 1.0, -0.2, 0.6, -1.0, 0.4, -0.7, 0.8, -0.4, 0.3, -0.9, 0.9, -0.6, 0.5, -0.8, 0.7));
k = 1.0 - exp(-2.0*ma.PI*tone/ma.SR);
lp(x) = (+(k*x)) ~ *(1.0 - k);
tap(i, v) = v@int(min(8191.0, size*(t(i)*ma.SR) + 0.5));
left(i) = g(i)*(1.0 - width*max(0.0, p(i)));
right(i) = g(i)*(1.0 - width*max(0.0, 0.0 - p(i)));
rooms(v) = sum(i, 24, tap(i, v)*left(i)), sum(i, 24, tap(i, v)*right(i));
process(x) = rooms(lp(x)) : (out, out) with { out(y) = x*(1.0 - mix) + mix*y; };
