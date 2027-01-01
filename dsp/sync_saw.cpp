// sync_saw: a sawtooth restarted by a second, slower oscillator (hard sync). The step where the sawtooth wraps
// and the step where it is restarted are both rounded by PolyBLEP, which costs one sample of delay. After
// Valimaki and Huovilainen 2007.
struct SyncSaw
{
    static constexpr int numInputs = 0, numOutputs = 1;

    float freq = 110.0f;
    float ratio = 2.7f;
    float sampleRate;
    float im, is, rm, rs;
    float m, s, last;

    void update()
    {
        const float sr = sampleRate;
        im = freq / sr;
        is = im * ratio;
        rm = 1.0f / im;
        rs = 1.0f / is;
    }

    void prepare (float rate)
    {
        sampleRate = rate;

        update();
    }

    void process (float* const* in, float* const* out, int n)
    {
        float* out1 = out[0];
        const float di = im, ds = is, ri = rm, rd = rs;
        float a = m, b = s, l = last;
        for (int i = 0; i < n; ++i)
        {
            float t = 0.0f, early = 0.0f, late = 0.0f;
            a += di;
            const bool sync = a >= 1.0f;
            if (sync)
            {
                a -= 1.0f;
                t = a * ri;
            }
            b += ds * (1.0f - t);
            if (b >= 1.0f)
            {
                b -= 1.0f;
                const float tw = t + b * rd;
                early = tw * tw;
                late = (1.0f - tw) * (1.0f - tw);
            }
            if (sync)
            {
                early += b * t * t;
                late += b * (1.0f - t) * (1.0f - t);
                b = ds * t;
            }
            out1[i] = (l - early) * 0.5f;
            l = 2.0f * b - 1.0f + late;
        }
        m = a; s = b; last = l;
    }
};
using Dsp = SyncSaw;
