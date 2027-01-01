// transient_shaper: a transient shaper: the gain in dB follows the ratio of a fast to a slow envelope, one
// pair that differs in attack and one that differs in release. Source: the differential envelopes of the SPL
// Transient Designer.
struct TransientShaper
{
    static constexpr int numInputs = 1, numOutputs = 1;

    float attack = 0.5f;
    float sustain = -0.3f;
    float speed = 0.02f;
    float gain = 0.0f;
    float sampleRate;
    float pa, ps, pr, pl;
    float fast, late, slow;

    void update()
    {
        const float sr = sampleRate;
        pa = std::exp (-1.0f / (0.001f * sr));
        ps = std::exp (-1.0f / (speed * sr));
        pr = std::exp (-1.0f / (0.05f * sr));
        pl = std::exp (-1.0f / (0.5f * sr));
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
        const float ka = pa, ks = ps, kr = pr, kl = pl, at = attack, su = sustain, gn = gain;
        float f = fast, l = late, s = slow;
        for (int i = 0; i < n; ++i)
        {
            const float x = in1[i];
            const float a = std::fabs (x);
            const float c1 = a > f ? ka : kr;
            f = f + (1.0f - c1) * (a - f);
            const float c2 = a > l ? ks : kr;
            l = l + (1.0f - c2) * (a - l);
            const float c3 = a > s ? ka : kl;
            s = s + (1.0f - c3) * (a - s);
            const float r1 = 20.0f * std::log10 (std::max (1.175494351e-38f, (f + 1.0e-6f) / (l + 1.0e-6f)));
            const float r2 = 20.0f * std::log10 (std::max (1.175494351e-38f, (s + 1.0e-6f) / (f + 1.0e-6f)));
            out1[i] = x * std::pow (10.0f, 0.05f * (std::max (-24.0f, std::min (24.0f, r1 * at + r2 * su)) + gn));
        }
        fast = f; late = l; slow = s;
    }
};
using Dsp = TransientShaper;
