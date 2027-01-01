import("stdfaust.lib");
// autocorr64: a running autocorrelation at lags 1 to 64, each product averaged by a one-pole filter. The first
// output is the strongest lag over 64, or zero when its strength is under the threshold; the second is that
// strength, relative to the power.
time = hslider("time", 0.02, 0.005, 0.2, 2e-05);
threshold = hslider("threshold", 0.05, 0.0, 0.5, 5e-05);
a = 1.0 - exp(-1.0/(time*ma.SR));
mean = *(a) : + ~ *(1.0 - a);
process(x) = search : result with {
  r(k) = mean(x*(x@k));
  search = (r(1), 1.0) : seq(j, 63, pick(j + 2));
  pick(k, m, i) = max(m, r(k)), select2(r(k) > m, i, k);
  result(m, i) = select2(s > threshold, 0.0, i/64.0), s with { s = m/max(0.000000001, r(0)); };
};
