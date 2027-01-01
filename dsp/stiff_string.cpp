// stiff_string: a stiff string of 64 points between simple supports, moved by an explicit finite-difference
// scheme with two losses and struck twice a second by a short parabolic force (Bilbao 2009).
struct StiffString
{
    static constexpr int numInputs = 0, numOutputs = 1;

    float freq = 110.0f;
    float stiffness = 0.2f;
    float decay = 2.0f;
    float sampleRate;
    float keep, kt, ks, kb;
    int period, count;
    float u[68], w[68];

    void update()
    {
        const float sr = sampleRate;
        const float lam = 130.0f * freq / sr;
        const float mu = 0.3f * stiffness;
        const float loss = 6.9077554f / (decay * sr);
        const float g = 1.0f / (1.0f + loss);
        keep = (1.0f - loss) * g;
        kt = lam * lam * g;
        ks = mu * mu * g;
        kb = 16.9f / sr * g;
        period = int (0.5f * sr);
    }

    void prepare (float rate)
    {
        sampleRate = rate;

        update();
    }

    void process (float* const* in, float* const* out, int n)
    {
        float* out1 = out[0];
        const float a = keep, ct = kt, cs = ks, cb = kb;
        int c = count;
        for (int s = 0; s < n; ++s)
        {
            const float t = float (c) * (1.0f / 48.0f);
            if (++c >= period)
                c = 0;
            u[0] = -u[2];
            u[67] = -u[65];
            float next[64];
            for (int k = 0; k < 64; ++k)
            {
                const int i = k + 2;
                const float d2 = u[i - 1] - 2.0f * u[i] + u[i + 1];
                const float d4 = u[i - 2] - 4.0f * (u[i - 1] + u[i + 1]) + 6.0f * u[i] + u[i + 2];
                const float dw = w[i - 1] - 2.0f * w[i] + w[i + 1];
                next[k] = a * w[i] + ct * d2 - cs * d4 + cb * dw;
            }
            next[12] += 0.05f * std::max (0.0f, t * (1.0f - t));
            for (int k = 0; k < 64; ++k)
            {
                w[k + 2] = next[k];
                u[k + 2] += next[k];
            }
            out1[s] = u[51];
        }
        count = c;
    }
};
using Dsp = StiffString;
