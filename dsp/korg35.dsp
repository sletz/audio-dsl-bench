import("stdfaust.lib");
// korg35: the low-pass filter of the Korg MS-10 and MS-20 in its linear form: three one-pole sections with
// zero-delay feedback. Faust's ve.korg35LPF.
cutoff = hslider("cutoff", 0.5, 0.1, 0.95, 8e-05);
q = hslider("q", 4.0, 0.7, 9.0, 0.0008);
process = ve.korg35LPF(cutoff, q);
