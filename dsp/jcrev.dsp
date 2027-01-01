import("stdfaust.lib");
// jcrev: Chowning's reverberator: three allpasses in series, then four feedback combs in parallel, mixed to
// four outputs. re.jcrev of Faust's libraries with a gain and a dry and wet mix.
gain = hslider("gain", 1.0, 0.0, 4.0, 0.0004);
mix = hslider("mix", 0.5, 0.0, 1.0, 0.0001);
process(x) = x : re.jcrev : par(i, 4, out) with { out(y) = x*(1.0 - mix) + (mix*gain)*y; };
