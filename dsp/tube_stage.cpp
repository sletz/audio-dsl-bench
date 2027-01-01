// tube_stage: a 12AX7 triode stage: a table of 1024 plate voltages solved once from Koren's equation and a 100
// kilohm load on 250 V, a bias that sinks while the grid conducts, and a DC blocker. Source: Koren 1996.
struct TubeStage
{
    static constexpr int numInputs = 1, numOutputs = 1;

    float drive = 5.0f;
    float bias = -1.2f;
    float sag = 3.0f;
    float level = 1.0f;
    float sampleRate;
    float k, p, g;
    float c, x1, y;
    float table[1024];

    void update()
    {
        const float sr = sampleRate;
        k = 1.0f - std::exp (-1.0f / (0.01f * sr));
        p = std::pow (0.995f, 44100.0f / sr);
        g = 0.01f * level;
    }

    void prepare (float rate)
    {
        sampleRate = rate;
        for (int i = 0; i < 1024; ++i)
        {
            const float vg = -6.0f + 8.0f * float (i) / 1023.0f;
            float a = 0.0f, b = 250.0f;
            for (int j = 0; j < 24; ++j)
            {
                const float m = 0.5f * (a + b);
                const float e1 = m / 600.0f * std::log (1.0f + std::exp (600.0f * (0.01f + vg / std::sqrt (300.0f + m * m))));
                if (m > 250.0f - 100000.0f * (2.0f * std::pow (e1, 1.4f) / 1060.0f))
                    b = m;
                else
                    a = m;
            }
            table[i] = 0.5f * (a + b);
        }
        update();
    }

    void process (float* const* in, float* const* out, int n)
    {
        const float* in1 = in[0];
        float* out1 = out[0];
        const float dr = drive, bi = bias, sg = sag, kc = k, pd = p, gn = g;
        float q = c, xp = x1, yy = y;
        for (int i = 0; i < n; ++i)
        {
            const float vg = dr * in1[i] + bi - sg * q;
            q += kc * (std::max (0.0f, vg) - q);
            const float pos = std::max (0.0f, std::min (1022.999f, (vg + 6.0f) * 127.875f));
            const int i0 = int (pos);
            const float a = table[i0];
            const float v = a + (pos - float (i0)) * (table[i0 + 1] - a);
            yy = v - xp + pd * yy;
            xp = v;
            out1[i] = yy * gn;
        }
        c = q; x1 = xp; y = yy;
    }
};
using Dsp = TubeStage;
