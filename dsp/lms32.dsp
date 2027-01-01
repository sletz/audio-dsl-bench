import("stdfaust.lib");
// lms32: a normalised LMS echo canceller: a 32-tap filter of the far signal, adapted every sample, is
// subtracted from the near signal, and the output is what remains (Widrow and Hoff 1960).
rate = hslider("rate", 0.2, 0.01, 1.0, 0.0001);
leak = hslider("leak", 0.0001, 0.0, 0.01, 1e-06);
process(x, d) = (step ~ si.bus(32)) : ba.selector(32, 33) with {
  power = x*x - (x@32)*(x@32) : + ~ _;
  step(w0, w1, w2, w3, w4, w5, w6, w7, w8, w9, w10, w11, w12, w13, w14, w15, w16, w17, w18, w19, w20, w21, w22, w23, w24, w25, w26, w27, w28, w29, w30, w31) =
    keep*w0 + g*(x@0), keep*w1 + g*(x@1), keep*w2 + g*(x@2), keep*w3 + g*(x@3), keep*w4 + g*(x@4), keep*w5 + g*(x@5), keep*w6 + g*(x@6), keep*w7 + g*(x@7), keep*w8 + g*(x@8), keep*w9 + g*(x@9), keep*w10 + g*(x@10), keep*w11 + g*(x@11), keep*w12 + g*(x@12), keep*w13 + g*(x@13), keep*w14 + g*(x@14), keep*w15 + g*(x@15), keep*w16 + g*(x@16), keep*w17 + g*(x@17), keep*w18 + g*(x@18), keep*w19 + g*(x@19), keep*w20 + g*(x@20), keep*w21 + g*(x@21), keep*w22 + g*(x@22), keep*w23 + g*(x@23), keep*w24 + g*(x@24), keep*w25 + g*(x@25), keep*w26 + g*(x@26), keep*w27 + g*(x@27), keep*w28 + g*(x@28), keep*w29 + g*(x@29), keep*w30 + g*(x@30), keep*w31 + g*(x@31), e with {
    keep = 1.0 - leak;
    e = d - (w0*(x@0) + w1*(x@1) + w2*(x@2) + w3*(x@3) + w4*(x@4) + w5*(x@5) + w6*(x@6) + w7*(x@7) + w8*(x@8) + w9*(x@9) + w10*(x@10) + w11*(x@11) + w12*(x@12) + w13*(x@13) + w14*(x@14) + w15*(x@15) + w16*(x@16) + w17*(x@17) + w18*(x@18) + w19*(x@19) + w20*(x@20) + w21*(x@21) + w22*(x@22) + w23*(x@23) + w24*(x@24) + w25*(x@25) + w26*(x@26) + w27*(x@27) + w28*(x@28) + w29*(x@29) + w30*(x@30) + w31*(x@31));
    g = rate*e/(0.01 + power);
  };
};
