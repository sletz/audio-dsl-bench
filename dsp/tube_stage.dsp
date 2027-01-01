import("stdfaust.lib");
// tube_stage: a 12AX7 triode stage: a table of 1024 plate voltages solved once from Koren's equation and a 100
// kilohm load on 250 V, a bias that sinks while the grid conducts, and a DC blocker. Source: Koren 1996.
drive = hslider("drive", 5.0, 0.5, 20.0, 0.002);
bias = hslider("bias", -1.2, -3.0, 0.0, 0.0003);
sag = hslider("sag", 3.0, 0.0, 10.0, 0.001);
level = hslider("level", 1.0, 0.0, 2.0, 0.0002);
size = 1024;
plate(vg) = (0.0, 250.0) : seq(i, 24, halve) : + : *(0.5) with {
  halve(a, b) = select2(over, m, a), select2(over, b, m) with {
    m = 0.5*(a + b);
    e1 = m/600.0*log(1.0 + exp(600.0*(0.01 + vg/sqrt(300.0 + m*m))));
    over = m > 250.0 - 100000.0*(2.0*pow(e1, 1.4)/1060.0);
  };
};
gen = plate(-6.0 + 8.0*float(ba.time)/1023.0);
k = 1.0 - exp(-1.0/(0.01*ma.SR));
grid(x) = (step ~ _) : (!, _) with {
  step(c) = c + k*(max(0.0, vg) - c), vg with { vg = drive*x + bias - sag*c; };
};
curve(vg) = a + (pos - float(i0))*(b - a) with {
  pos = max(0.0, min(1022.999, (vg + 6.0)*127.875));
  i0 = int(pos);
  a = rdtable(size, gen, i0);
  b = rdtable(size, gen, i0 + 1);
};
process = grid : curve : fi.dcblocker : *(0.01*level);
