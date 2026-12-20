// tools/flow_check.sh NAME: the Flow port against the hand-written C++ port it follows, on the harness input
// (16 channels of the same deterministic noise, 256-frame blocks, 48 kHz). Prints the relative RMS and the
// largest absolute difference over 4 s, then a rough ns/sample of both. A quick check while writing a port;
// the bench compares every engine with Faust cpp-scal.
#include <algorithm>
#include <chrono>
#include <cmath>
#include <cstdint>
#include <cstdio>
#include <memory>
#include <vector>

#include "ext_dsp.h"

dsp* make_cxx_strict();
dsp* make_flow_strict();

static const int BS = 256, SR = 48000, NCH = 16, NB = 64;

int main() {
    std::unique_ptr<dsp> ref(make_cxx_strict()), port(make_flow_strict());
    if (!ref || !port) { fprintf(stderr, "flow_check: missing port\n"); return 1; }
    if (ref->getNumInputs() != port->getNumInputs() || ref->getNumOutputs() != port->getNumOutputs()) {
        fprintf(stderr, "flow_check: audio ports differ: C++ %d/%d, Flow %d/%d\n", ref->getNumInputs(),
                ref->getNumOutputs(), port->getNumInputs(), port->getNumOutputs());
        return 1;
    }
    std::vector<float> noise((size_t)NB * BS * NCH);
    uint32_t seed = 22222;
    for (auto& x : noise) { seed = seed * 1664525u + 1013904223u; x = ((int32_t)seed) * (0.5f / 2147483648.0f); }
    float* in[NB][NCH];
    for (int b = 0; b < NB; b++)
        for (int c = 0; c < NCH; c++) in[b][c] = &noise[((size_t)b * NCH + c) * BS];
    alignas(64) static float o1[NCH][BS], o2[NCH][BS];
    float *p1[NCH], *p2[NCH];
    for (int c = 0; c < NCH; c++) { p1[c] = o1[c]; p2[c] = o2[c]; }

    ref->init(SR);
    port->init(SR);
    const int nout = ref->getNumOutputs();
    double se = 0, sr = 0, mx = 0;
    bool finite = true;
    long first = -1;
    for (int b = 0; b < 4 * SR / BS; b++) {
        ref->compute(BS, in[b % NB], p1);
        port->compute(BS, in[b % NB], p2);
        for (int c = 0; c < nout; c++)
            for (int i = 0; i < BS; i++) {
                double d = std::fabs((double)o1[c][i] - o2[c][i]);
                if (!std::isfinite(o2[c][i])) finite = false;
                if (d > 0 && first < 0) first = (long)b * BS + i;
                se += d * d;
                sr += (double)o1[c][i] * o1[c][i];
                mx = std::max(mx, d);
            }
    }
    double rel = sr > 0 ? std::sqrt(se / sr) : std::sqrt(se);
    printf("rel_rms %.3g  max_abs %.3g  %s  first difference at sample %ld  (reference rms %.4g)\n", rel, mx,
           finite ? "finite" : "NONFINITE", first, std::sqrt(sr / ((double)nout * BS * (4 * SR / BS))));

    // a warm-up of both, then 15 rounds that alternate which one runs first; the median of each
    auto round = [&](dsp* d, float** o) {
        auto t0 = std::chrono::steady_clock::now();
        for (int b = 0; b < 1000; b++) d->compute(BS, in[b % NB], o);
        return std::chrono::duration<double, std::nano>(std::chrono::steady_clock::now() - t0).count() /
               (1000.0 * BS);
    };
    for (int r = 0; r < 3; r++) { round(ref.get(), p1); round(port.get(), p2); }
    std::vector<double> c, f;
    for (int r = 0; r < 15; r++) {
        if (r % 2) { f.push_back(round(port.get(), p2)); c.push_back(round(ref.get(), p1)); }
        else { c.push_back(round(ref.get(), p1)); f.push_back(round(port.get(), p2)); }
    }
    std::sort(c.begin(), c.end());
    std::sort(f.begin(), f.end());
    double tc = c[7], tf = f[7];
    printf("ns/sample  C++ %.3f  Flow %.3f  (Flow/C++ %.2f)\n", tc, tf, tf / tc);
    return 0;
}
