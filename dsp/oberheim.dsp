import("stdfaust.lib");
// oberheim: the state-variable filter of the Oberheim SEM with a cubic clipper on its band-pass integrator,
// and its band-stop, band-pass, high-pass and low-pass outputs. Faust's ve.oberheim.
cutoff = hslider("cutoff", 0.5, 0.1, 0.95, 8e-05);
q = hslider("q", 2.0, 0.5, 10.0, 0.0009);
process = ve.oberheim(cutoff, q);
