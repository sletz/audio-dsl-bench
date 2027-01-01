import("stdfaust.lib");
// tonestack: the treble, middle and bass network of the 1959 Fender Bassman as one third-order filter (Yeh and
// Smith 2006). Faust's bassman of tonestacks.lib.
treble = hslider("treble", 0.5, 0.0, 1.0, 0.0001);
middle = hslider("middle", 0.5, 0.0, 1.0, 0.0001);
bass = hslider("bass", 0.5, 0.0, 1.0, 0.0001);
ts = library("tonestacks.lib");
process = ts.bassman(treble, middle, bass);
