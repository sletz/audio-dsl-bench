import("stdfaust.lib");
// wavetable: a wavetable oscillator: two tables of 2048 points, read with linear interpolation and crossfaded
// by morph.
freq = hslider("freq", 220.0, 20.0, 4000.0, 0.4);
morph = hslider("morph", 0.5, 0.0, 1.0, 0.0001);
wrap(x) = x - floor(x);
ph = (+(freq/ma.SR) : wrap) ~ _;
genA = sum(h, 8, sin(2.0*ma.PI*(h + 1)*float(ba.time)/2048.0)/(h + 1));
genB = sum(h, 4, sin(2.0*ma.PI*(2*h + 1)*float(ba.time)/2048.0)/(2*h + 1));
pos = ph*2048.0;
i0 = int(pos) & 2047;
i1 = (i0 + 1) & 2047;
fr = pos - floor(pos);
rd(g) = a + fr*(b - a) with { a = rdtable(2048, g, i0); b = rdtable(2048, g, i1); };
process = (rd(genA)*(1.0 - morph) + rd(genB)*morph)*0.5;
