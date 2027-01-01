// formant5: a voice in the manner of Klatt's parallel synthesizer (1980): an impulse train, each impulse
// shared between its two nearest samples, through five two-pole formant resonators in parallel, moved between
// two vowels.
struct Formant5
{
    static constexpr int numInputs = 0, numOutputs = 1;

    float freq = 120.0f;
    float vowel = 0.3f;
    float size = 1.0f;
    float width = 1.0f;
    float sampleRate;
    static constexpr float HZA[5] = { 730.0f, 1090.0f, 2440.0f, 3400.0f, 4500.0f };
    static constexpr float HZB[5] = { 270.0f, 2290.0f, 3010.0f, 3700.0f, 4600.0f };
    static constexpr float BW[5] = { 60.0f, 90.0f, 130.0f, 150.0f, 200.0f };
    static constexpr float AMP[5] = { 1.0f, -0.6f, 0.35f, -0.2f, 0.1f };
    float a[5], b[5], c[5], inc, r;
    float y1[5], y2[5], ph, late;

    void update()
    {
        const float sr = sampleRate;
        const float pi = 3.1415926535897932f;
        for (int i = 0; i < 5; ++i)
        {
            const float f = (HZA[i] + vowel * (HZB[i] - HZA[i])) * size;
            c[i] = std::exp (-2.0f * pi * BW[i] * width / sr);
            b[i] = 2.0f * std::exp (-pi * BW[i] * width / sr) * std::cos (2.0f * pi * f / sr);
            a[i] = (1.0f - b[i] + c[i]) * AMP[i];
        }
        inc = freq / sr;
        r = 1.0f / inc;
    }

    void prepare (float rate)
    {
        sampleRate = rate;

        update();
    }

    void process (float* const* in, float* const* out, int n)
    {
        float* out1 = out[0];
        const float d = inc, ri = r;
        float p = ph, l = late;
        for (int s = 0; s < n; ++s)
        {
            float x = l;
            l = 0.0f;
            p += d;
            if (p >= 1.0f)
            {
                p -= 1.0f;
                const float t = p * ri;
                x += t;
                l = 1.0f - t;
            }
            float acc = 0.0f;
            for (int i = 0; i < 5; ++i)
            {
                const float y = a[i] * x - c[i] * y2[i] + b[i] * y1[i];
                y2[i] = y1[i];
                y1[i] = y;
                acc += y;
            }
            out1[s] = acc * 4.0f;
        }
        ph = p; late = l;
    }
};
using Dsp = Formant5;
