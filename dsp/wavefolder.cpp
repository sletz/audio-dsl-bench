// wavefolder: the Buchla 259 timbre circuit up to 5.4 V, the range in which four of its folding cells conduct:
// four dead-zone stages in parallel with the input, then the circuit's one-pole lowpass. Source: Esqueda et
// al. 2017, without the antialiasing.
struct Wavefolder
{
    static constexpr int numInputs = 1, numOutputs = 1;

    float timbre = 8.0f;
    float symmetry = 0.3f;
    float tone = 1330.0f;
    float level = 0.5f;
    float sampleRate;
    float k, lp;

    void update()
    {
        const float sr = sampleRate;
        k = 1.0f - std::exp (-6.2831853071795862f * tone / sr);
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
        const float ti = timbre, sy = symmetry, kl = k, gn = level;
        float z = lp;
        for (int i = 0; i < n; ++i)
        {
            const float v = std::min (5.4f, std::max (-5.4f, ti * in1[i] + sy));
            const float a = std::fabs (v);
            const float c1 = 0.8333f * std::max (0.0f, a - 0.6f);
            const float c2 = 0.5743f * std::max (0.0f, a - 1.8f);
            const float c3 = 0.3768f * std::max (0.0f, a - 2.994f);
            const float c4 = 0.2673f * std::max (0.0f, a - 4.08f);
            const float y = 5.0f * a - 12.0f * c1 + 17.647f * c2 - 27.777f * c3 + 36.363f * c4;
            z = kl * (v < 0.0f ? -y : y) + (1.0f - kl) * z;
            out1[i] = z * gn;
        }
        lp = z;
    }
};
using Dsp = Wavefolder;
