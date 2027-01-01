import("stdfaust.lib");
// tape_hysteresis: tape magnetisation by the Jiles-Atherton equation, integrated over each sample by one
// fourth-order Runge-Kutta step along a straight change of the field, then a DC blocker. Source: Chowdhury
// 2019, without the bias signal and the oversampling.
drive = hslider("drive", 1.5, 0.1, 3.0, 0.0003);
coercivity = hslider("coercivity", 27.0, 20.0, 80.0, 0.006);
reversible = hslider("reversible", 0.17, 0.02, 0.5, 5e-05);
level = hslider("level", 2.0, 0.0, 8.0, 0.0008);
al = 560.0/22000.0;
c1 = (1.0 - reversible)*(22000.0/560.0);
kp = (1.0 - reversible)*coercivity*(1000.0/560.0);
slope(s, h, m) = (select2(s*d > 0.0, 0.0, c1*d/(kp*s - d)) + reversible*lp)/(1.0 - reversible*al*lp) with {
  q = h + al*m;
  q2 = q*q;
  small = abs(q) < 0.3;
  u = max(0.3, abs(q));
  ct = 1.0/ma.tanh(u);
  big = ct - 1.0/u;
  lang = select2(small, select2(q < 0.0, big, 0.0 - big), q*(1.0/3.0 - q2*(1.0/45.0 - q2*(2.0/945.0))));
  lp = select2(small, 1.0/(u*u) - ct*ct + 1.0, 1.0/3.0 - q2*(1.0/15.0 - q2*(2.0/189.0)));
  d = lang - m;
};
tape(h) = step ~ _ with {
  step(m) = max(-1.0, min(1.0, m + (k1 + 2.0*k2 + 2.0*k3 + k4)/6.0)) with {
    dh = h - h';
    s = select2(dh < 0.0, 1.0, -1.0);
    hm = h' + 0.5*dh;
    k1 = dh*slope(s, h', m);
    k2 = dh*slope(s, hm, m + 0.5*k1);
    k3 = dh*slope(s, hm, m + 0.5*k2);
    k4 = dh*slope(s, h, m + k3);
  };
};
process = *(drive) : tape : fi.dcblocker : *(level);
