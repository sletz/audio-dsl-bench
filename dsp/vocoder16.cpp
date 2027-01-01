// vocoder16: a sixteen-band channel vocoder: matched band-pass filters on the modulator and the carrier, and a
// one-pole envelope of each modulator band that sets the level of the carrier band.
struct Vocoder16
{
    static constexpr int numInputs = 2, numOutputs = 1;

    float q = 4.0f;
    float follow = 0.01f;
    float gain = 8.0f;
    float sampleRate;
    float fk;
    float b0[16], a1[16], a2[16];
    float m1[16], m2[16], c1[16], c2[16], en[16];

    void update()
    {
        const float sr = sampleRate;
        fk = 1.0f - std::exp (-1.0f / (follow * sr));
        for (int k = 0; k < 16; ++k)
        {
            const float w = 6.2831853071795862f * 100.0f * std::pow (2.0f, 0.4f * float (k)) / sr;
            const float al = std::sin (w) / (2.0f * q);
            b0[k] = al / (1.0f + al);
            a1[k] = -2.0f * std::cos (w) / (1.0f + al);
            a2[k] = (1.0f - al) / (1.0f + al);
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
        const float* in2 = in[1];
        float* out1 = out[0];
        const float f = fk, g = gain;
        for (int i = 0; i < n; ++i)
        {
            const float m = in1[i], c = in2[i];
            float acc = 0.0f;
            for (int k = 0; k < 16; ++k)
            {
                const float ym = b0[k] * m + m1[k];
                m1[k] = m2[k] - a1[k] * ym;
                m2[k] = 0.0f - b0[k] * m - a2[k] * ym;
                const float yc = b0[k] * c + c1[k];
                c1[k] = c2[k] - a1[k] * yc;
                c2[k] = 0.0f - b0[k] * c - a2[k] * yc;
                en[k] = f * std::fabs (ym) + (1.0f - f) * en[k];
                acc += yc * en[k];
            }
            out1[i] = acc * g;
        }
    }
};
using Dsp = Vocoder16;
