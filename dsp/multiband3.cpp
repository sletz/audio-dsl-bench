// multiband3: a three-band compressor: a fourth-order Linkwitz-Riley crossover, one compressor a band with
// slower times in the lower bands, and the sum. Source: fi.crossover3LR4 and co.compressor_mono of Faust's
// libraries.
struct Multiband3
{
    static constexpr int numInputs = 1, numOutputs = 1;

    float low = 250.0f;
    float high = 2500.0f;
    float threshold = -30.0f;
    float ratio = 3.0f;
    float makeup = 6.0f;
    float sampleRate;
    static constexpr float ATT[3] = { 0.02f, 0.01f, 0.003f };
    static constexpr float REL[3] = { 0.2f, 0.1f, 0.05f };
    static constexpr float k = 1.4142135623730951f;
    float ga, ka, da, gb, kb, db, slope, gain;
    float pa[3], pr[3], pk[3];
    float s1[9], s2[9], env[3], prev[3], err[3];

    void update()
    {
        const float sr = sampleRate;
        ga = std::tan (3.14159265358979323846f * low / sr);
        ka = ga + k;
        da = 1.0f / (1.0f + ga * ka);
        gb = std::tan (3.14159265358979323846f * high / sr);
        kb = gb + k;
        db = 1.0f / (1.0f + gb * kb);
        for (int b = 0; b < 3; ++b)
        {
            pa[b] = std::exp (-1.0f / (ATT[b] * sr));
            pr[b] = std::exp (-1.0f / (REL[b] * sr));
            pk[b] = std::exp (-1.0f / (0.5f * ATT[b] * sr));
        }
        slope = 1.0f / ratio - 1.0f;
        gain = std::pow (10.0f, 0.05f * makeup);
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
        const float g1 = ga, k1 = ka, d1 = da, g2 = gb, k2 = kb, d2 = db, sl = slope, mk = gain, th = threshold;
        for (int q = 0; q < n; ++q)
        {
            const float x = in1[q];
            float lo = x;
            for (int i = 0; i < 2; ++i)
            {
                const float hp = (lo - k1 * s1[i] - s2[i]) * d1;
                const float v1 = g1 * hp + s1[i];
                const float v2 = g1 * v1 + s2[i];
                s1[i] = v1 + g1 * hp;
                s2[i] = v2 + g1 * v1;
                lo = v2;
            }
            float up = x;
            for (int i = 2; i < 4; ++i)
            {
                const float hp = (up - k1 * s1[i] - s2[i]) * d1;
                const float v1 = g1 * hp + s1[i];
                const float v2 = g1 * v1 + s2[i];
                s1[i] = v1 + g1 * hp;
                s2[i] = v2 + g1 * v1;
                up = up - k * v1 - v2;
            }
            const float h0 = (lo - k2 * s1[4] - s2[4]) * d2;
            const float w1 = g2 * h0 + s1[4];
            const float w2 = g2 * w1 + s2[4];
            s1[4] = w1 + g2 * h0;
            s2[4] = w2 + g2 * w1;
            float mid = up;
            for (int i = 5; i < 7; ++i)
            {
                const float hp = (mid - k2 * s1[i] - s2[i]) * d2;
                const float v1 = g2 * hp + s1[i];
                const float v2 = g2 * v1 + s2[i];
                s1[i] = v1 + g2 * hp;
                s2[i] = v2 + g2 * v1;
                mid = v2;
            }
            for (int i = 7; i < 9; ++i)
            {
                const float hp = (up - k2 * s1[i] - s2[i]) * d2;
                const float v1 = g2 * hp + s1[i];
                const float v2 = g2 * v1 + s2[i];
                s1[i] = v1 + g2 * hp;
                s2[i] = v2 + g2 * v1;
                up = up - k * v1 - v2;
            }
            const float bands[3] = { lo - 2.0f * k * w1, mid, up };
            float acc = 0.0f;
            for (int b = 0; b < 3; ++b)
            {
                const float y = bands[b];
                const float a = std::fabs (y);
                const float c = a > env[b] ? pa[b] : pr[b];
                const float e = env[b] + (1.0f - c) * (a - env[b]);
                env[b] = e;
                const float gdb = std::max (20.0f * std::log10 (std::max (1.175494351e-38f, e)) - th, 0.0f) * sl;
                const float r = pk[b] * (err[b] + (prev[b] - gdb));
                err[b] = r;
                prev[b] = gdb;
                acc += y * std::pow (10.0f, 0.05f * (gdb + r));
            }
            out1[q] = acc * mk;
        }
    }
};
using Dsp = Multiband3;
