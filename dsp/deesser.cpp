// deesser: a de-esser: a band-pass at the sibilance frequency drives a compressor whose gain is applied to the
// whole signal. Source: textbook, from fi.svf.bp and co.compression_gain_mono of Faust's libraries.
struct Deesser
{
    static constexpr int numInputs = 1, numOutputs = 1;

    float freq = 6500.0f;
    float threshold = -30.0f;
    float ratio = 4.0f;
    float release = 0.05f;
    float sampleRate;
    float g, gk, d, pa, pr, pk, slope;
    float s1, s2, env, prev, err;

    void update()
    {
        const float sr = sampleRate;
        g = std::tan (3.14159265358979323846f * freq / sr);
        gk = g + 1.0f;
        d = 1.0f / (1.0f + g * gk);
        pa = std::exp (-1.0f / (0.001f * sr));
        pr = std::exp (-1.0f / (release * sr));
        pk = std::exp (-1.0f / (0.0005f * sr));
        slope = 1.0f / ratio - 1.0f;
    }

    void prepare (float rate)
    {
        sampleRate = rate;

        update();
    }

    void process (float* const* in, float* const* out, int n)
    {
        const float* in1 = in[0];
        float* out1 = out[0];
        const float cg = g, cgk = gk, cd = d, ka = pa, kr = pr, kk = pk, sl = slope, th = threshold;
        float z1 = s1, z2 = s2, e = env, pv = prev, er = err;
        for (int i = 0; i < n; ++i)
        {
            const float x = in1[i];
            const float hp = (x - cgk * z1 - z2) * cd;
            const float v1 = cg * hp + z1;
            const float v2 = cg * v1 + z2;
            z1 = v1 + cg * hp;
            z2 = v2 + cg * v1;
            const float a = std::fabs (v1);
            const float c = a > e ? ka : kr;
            e = e + (1.0f - c) * (a - e);
            const float gdb = std::max (20.0f * std::log10 (std::max (1.175494351e-38f, e)) - th, 0.0f) * sl;
            er = kk * (er + (pv - gdb));
            pv = gdb;
            out1[i] = x * std::pow (10.0f, 0.05f * (gdb + er));
        }
        s1 = z1; s2 = z2; env = e; prev = pv; err = er;
    }
};
using Dsp = Deesser;
