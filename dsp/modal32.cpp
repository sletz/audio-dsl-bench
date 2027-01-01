// modal32: a struck bar as 32 two-pole resonators in parallel, with stretched partials and a decay that
// shortens with the partial's number. The input excites every mode.
struct Modal32
{
    static constexpr int numInputs = 1, numOutputs = 1;

    float freq = 110.0f;
    float decay = 1.0f;
    float stretch = 0.0005f;
    float sampleRate;
    float a1[32], a2[32], g[32];
    float y1[32], y2[32];

    void update()
    {
        const float sr = sampleRate;
        for (int k = 0; k < 32; ++k)
        {
            const float m = float (k) + 1.0f;
            const float w = 6.2831853071795862f * freq * m * std::sqrt (1.0f + stretch * m * m) / sr;
            const float r = std::exp (-6.9077554f * (1.0f + 0.1f * m) / (decay * sr));
            a1[k] = 2.0f * r * std::cos (w);
            a2[k] = r * r;
            g[k] = std::sin (w) / m;
        }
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
        for (int i = 0; i < n; ++i)
        {
            const float x = in1[i];
            float acc = 0.0f;
            for (int k = 0; k < 32; ++k)
            {
                const float y = x * g[k] + a1[k] * y1[k] - a2[k] * y2[k];
                y2[k] = y1[k];
                y1[k] = y;
                acc += y;
            }
            out1[i] = acc * 0.02f;
        }
    }
};
using Dsp = Modal32;
