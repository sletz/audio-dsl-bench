// leslie: a rotary speaker after Smith, Serafin, Abel and Berners 2002: a second-order crossover, a horn and a
// drum that reach their speed at a constant acceleration each, and for each of two microphones a moving delay
// and a level per rotor.
struct Leslie
{
    static constexpr int numInputs = 1, numOutputs = 2;

    float speed = 6.0f;
    float crossover = 800.0f;
    float doppler = 0.8f;
    float tremolo = 0.5f;
    float sampleRate;
    float ms, per, g, a1, a2;
    float rate[2], pull[2], swing[2];
    float s1, s2;
    float sp[2], ph[2];
    float buf[2][1024];
    int w;

    void update()
    {
        const float sr = sampleRate;
        ms = 0.001f * sr;
        per = 1.0f / sr;
        g = std::tan (3.1415926535897931f * crossover / sr);
        a1 = 1.0f / (1.0f + g * (g + 2.0f));
        a2 = g * a1;
        rate[0] = 0.85f * speed;
        rate[1] = speed;
        pull[0] = 2.0f / sr;
        pull[1] = 8.0f / sr;
        swing[0] = 0.2f * doppler;
        swing[1] = 0.5f * doppler;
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
        float* out2 = out[1];
        const float gc = g, c1 = a1, c2 = a2, scale = ms, step = per, tr = tremolo;
        float z1 = s1, z2 = s2;
        int t = w;
        for (int q = 0; q < n; ++q)
        {
            const float x = in1[q];
            const float b = c1 * z1 + c2 * (x - z2);
            const float low = z2 + gc * b;
            z1 = 2.0f * b - z1;
            z2 = 2.0f * low - z2;
            buf[0][t] = low;
            buf[1][t] = x - 2.0f * b - low;
            float l = 0.0f, r = 0.0f;
            for (int k = 0; k < 2; ++k)
            {
                sp[k] = sp[k] + std::max (0.0f - pull[k], std::min (pull[k], rate[k] - sp[k]));
                float p = ph[k] + sp[k] * step;
                p -= std::floor (p);
                ph[k] = p;
                const float c = std::cos (6.2831853071795862f * p), s = std::sin (6.2831853071795862f * p);
                const float dl = (0.6f + swing[k] * c) * scale;
                const int il = int (std::max (0.0f, std::min (1000.0f, dl)));
                const float fl = dl - float (il);
                const float dr = (0.6f + swing[k] * s) * scale;
                const int ir = int (std::max (0.0f, std::min (1000.0f, dr)));
                const float fr = dr - float (ir);
                l += (buf[k][(t - il) & 1023] * (1.0f - fl) + buf[k][(t - il - 1) & 1023] * fl) * (1.0f - tr * (0.5f + 0.5f * c));
                r += (buf[k][(t - ir) & 1023] * (1.0f - fr) + buf[k][(t - ir - 1) & 1023] * fr) * (1.0f - tr * (0.5f + 0.5f * s));
            }
            t = (t + 1) & 1023;
            out1[q] = l;
            out2[q] = r;
        }
        s1 = z1; s2 = z2; w = t;
    }
};
using Dsp = Leslie;
