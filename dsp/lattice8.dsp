import("stdfaust.lib");
// lattice8: an eighth-order lattice-ladder filter: the forward wave runs down the eight reflection
// coefficients, the backward wave comes back up one sample late, and the output is a weighted sum of the
// backward waves.
depth = hslider("depth", 0.9, 0.0, 1.0, 0.0001);
gain = hslider("gain", 0.5, 0.0, 2.0, 0.0002);
rk(i) = depth*ba.take(i + 1, (0.92, -0.85, 0.7, -0.62, 0.48, -0.35, 0.22, -0.12));
v(i) = ba.take(i + 1, (0.05, 0.1, 0.18, 0.25, 0.3, 0.25, 0.18, 0.1, 0.05));
lattice(x) = (step ~ si.bus(8)) : (si.block(8), _) with {
  step(b0,b1,b2,b3,b4,b5,b6,b7) = f0, n1, n2, n3, n4, n5, n6, n7, y with {
    f7 = x - rk(7)*b7;
    f6 = f7 - rk(6)*b6;
    f5 = f6 - rk(5)*b5;
    f4 = f5 - rk(4)*b4;
    f3 = f4 - rk(3)*b3;
    f2 = f3 - rk(2)*b2;
    f1 = f2 - rk(1)*b1;
    f0 = f1 - rk(0)*b0;
    n1 = rk(0)*f0 + b0;
    n2 = rk(1)*f1 + b1;
    n3 = rk(2)*f2 + b2;
    n4 = rk(3)*f3 + b3;
    n5 = rk(4)*f4 + b4;
    n6 = rk(5)*f5 + b5;
    n7 = rk(6)*f6 + b6;
    n8 = rk(7)*f7 + b7;
    y = v(0)*f0 + v(1)*n1 + v(2)*n2 + v(3)*n3 + v(4)*n4 + v(5)*n5 + v(6)*n6 + v(7)*n7 + v(8)*n8;
  };
};
process = lattice : *(gain);
