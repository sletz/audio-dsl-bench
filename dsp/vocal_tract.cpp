// vocal_tract: a Kelly-Lochbaum vocal tract: 44 cylindrical sections, one sample long each, with a scattering
// junction between neighbours, driven by Rosenberg's polynomial glottal pulse. The tongue and the lips set the
// areas (Kelly and Lochbaum 1962).
struct VocalTract
{
    static constexpr int numInputs = 0, numOutputs = 1;

    float freq = 120.0f;
    float tongue = 0.4f;
    float constriction = 0.7f;
    float lips = 0.8f;
    float sampleRate;
    float inc;
    float ph;
    float kr[44], r[44], l[44];

    void update()
    {
        const float sr = sampleRate;
        inc = freq / sr;
        const float centre = 12.0f + 20.0f * tongue;
        float area[44];
        for (int i = 0; i < 44; ++i)
        {
            const float rest = i < 7 ? 0.6f : (i < 12 ? 1.1f : (i < 39 ? 1.5f : 1.5f * lips));
            const float v = std::max (-1.0f, std::min (1.0f, (float (i) - centre) * 0.1f));
            const float d = rest * (1.0f - 0.85f * constriction * (0.5f + 0.5f * std::cos (3.14159265358979f * v)));
            area[i] = d * d;
        }
        for (int i = 1; i < 44; ++i)
            kr[i] = (area[i - 1] - area[i]) / (area[i - 1] + area[i]);
    }

    void prepare (float rate)
    {
        sampleRate = rate;

        update();
    }

    void process (float* const* in, float* const* out, int n)
    {
        float* out1 = out[0];
        const float di = inc;
        float p = ph;
        for (int s = 0; s < n; ++s)
        {
            p += di;
            p -= std::floor (p);
            float g = 0.0f;
            if (p < 0.4f)
            {
                const float u = p * 2.5f;
                g = u * u * (3.0f - 2.0f * u);
            }
            else if (p < 0.56f)
            {
                const float u = (p - 0.4f) * 6.25f;
                g = 1.0f - u * u;
            }
            float jr[44], jl[44];
            jr[0] = 0.75f * l[0] + g;
            for (int i = 1; i < 44; ++i)
            {
                const float w = kr[i] * (r[i - 1] + l[i]);
                jr[i] = r[i - 1] - w;
                jl[i - 1] = l[i] + w;
            }
            jl[43] = -0.85f * r[43];
            for (int i = 0; i < 44; ++i)
            {
                r[i] = jr[i] * 0.999f;
                l[i] = jl[i] * 0.999f;
            }
            out1[s] = r[43] * 0.25f;
        }
        ph = p;
    }
};
using Dsp = VocalTract;
