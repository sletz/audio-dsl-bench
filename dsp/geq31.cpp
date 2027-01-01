// geq31: a graphic equaliser: 31 peaking filters in series at the third-octave centres of ISO 266. Each has
// the transfer function of the RBJ cookbook's peaking filter and is built as a state-variable section, which
// stays accurate in single precision at 20 Hz. The gains in dB lie on two straight lines through low (20 Hz),
// mid (630 Hz) and high (20 kHz). Faust's fi.svf.bell.
struct Geq31
{
    static constexpr int numInputs = 1, numOutputs = 1;

    float low = 4.0f;
    float mid = -3.0f;
    float high = 5.0f;
    float q = 4.3f;
    float sampleRate;
    static constexpr float F[31] = { 20.0f, 25.0f, 31.5f, 40.0f, 50.0f, 63.0f, 80.0f, 100.0f, 125.0f, 160.0f, 200.0f, 250.0f, 315.0f, 400.0f, 500.0f, 630.0f, 800.0f, 1000.0f, 1250.0f, 1600.0f, 2000.0f, 2500.0f, 3150.0f, 4000.0f, 5000.0f, 6300.0f, 8000.0f, 10000.0f, 12500.0f, 16000.0f, 20000.0f };
    float g[31];
    float c[31];
    float norm[31];
    float m[31];
    float s1[31];
    float s2[31];

    void update()
    {
        const float sr = sampleRate;
        for (int k = 0; k < 31; ++k)
        {
            const float p = float (k) / 15.0f;
            const float db = low * std::max (0.0f, 1.0f - p) + mid * (1.0f - std::abs (p - 1.0f)) + high * std::max (0.0f, p - 1.0f);
            const float A = std::pow (10.0f, db / 40.0f);
            const float t = std::tan (std::max (0.0f, std::min (3.1415926535897932f * F[k] / sr, 0.499f * 3.1415926535897932f)));
            const float r = 1.0f / (q * A);
            g[k] = t;
            c[k] = t + r;
            norm[k] = 1.0f / (1.0f + t * (t + r));
            m[k] = r * (A * A - 1.0f);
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
            float x = in1[i];
            for (int k = 0; k < 31; ++k)
            {
                const float d1 = g[k] * ((x - c[k] * s1[k] - s2[k]) * norm[k]);
                const float v1 = d1 + s1[k];
                const float d2 = g[k] * v1;
                s1[k] = v1 + d1;
                s2[k] = s2[k] + 2.0f * d2;
                x = x + m[k] * v1;
            }
            out1[i] = x;
        }
    }
};
using Dsp = Geq31;
