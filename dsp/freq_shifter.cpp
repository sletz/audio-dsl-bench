// freq_shifter: a single-sideband frequency shifter: two chains of four second-order allpasses give a pair of
// signals a quarter cycle apart, which a sine and a cosine move up by shift.
struct FreqShifter
{
    static constexpr int numInputs = 1, numOutputs = 1;

    float shift = 100.0f;
    float mix = 1.0f;
    float sampleRate;
    static constexpr float C[8] = { 0.479400866f, 0.876218494f, 0.97659759f, 0.997499256f, 0.161758498f, 0.733028932f, 0.9453497f, 0.990599157f };
    float inc;
    float ph, late;
    float x1[8], x2[8], y1[8], y2[8];

    void update()
    {
        const float sr = sampleRate;
        inc = shift / sr;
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
        const float d = inc, m = mix;
        float p = ph, l = late;
        for (int i = 0; i < n; ++i)
        {
            const float x = in1[i];
            p += d;
            p -= std::floor (p);
            float r = x, q = x;
            for (int k = 0; k < 4; ++k)
            {
                const float y = C[k] * (r + y2[k]) - x2[k];
                x2[k] = x1[k];
                x1[k] = r;
                y2[k] = y1[k];
                y1[k] = y;
                r = y;
                const float z = C[k + 4] * (q + y2[k + 4]) - x2[k + 4];
                x2[k + 4] = x1[k + 4];
                x1[k + 4] = q;
                y2[k + 4] = y1[k + 4];
                y1[k + 4] = z;
                q = z;
            }
            const float w = 6.2831853071795862f * p;
            out1[i] = x * (1.0f - m) + m * (l * std::cos (w) - q * std::sin (w));
            l = r;
        }
        ph = p; late = l;
    }
};
using Dsp = FreqShifter;
