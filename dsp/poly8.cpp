// poly8: eight subtractive voices on a fixed chord, started one after another by a counter: a PolyBLEP
// sawtooth, a state-variable lowpass whose tangent coefficient is raised by the envelope, and en.adsr, summed.
struct Poly8
{
    static constexpr int numInputs = 0, numOutputs = 1;

    float freq = 110.0f;
    float cutoff = 800.0f;
    float res = 0.6f;
    float sweep = 2.0f;
    float rate = 1.0f;
    float sampleRate;
    static constexpr float NOTE[8] = { 1.0f, 1.5f, 2.0f, 2.3784142f, 2.9966142f, 3.5635949f, 4.0f, 4.4898482f };
    float step[8], inc[8], r[8];
    float an, up, down, top, rel, g0, k;
    int period;
    float ph[8], s1[8], s2[8], on[8];
    int off[8], held[8];
    int count;

    void update()
    {
        const float sr = sampleRate;
        for (int v = 0; v < 8; ++v)
        {
            inc[v] = step[v] * freq;
            r[v] = 1.0f / inc[v];
        }
        g0 = std::tan (3.1415926535897932f * cutoff / sr);
        k = 2.0f * (1.0f - res);
        period = int (sr / rate);
    }

    void prepare (float rate)
    {
        sampleRate = rate;
        for (int v = 0; v < 8; ++v)
            step[v] = NOTE[v] / rate;
        an = std::max (1.0f, 0.01f * rate);
        up = 1.0f / an;
        down = (1.0f - 0.6f) / std::max (1.0f, 0.2f * rate);
        top = 1.0f + an * down;
        rel = 1.0f / std::max (1.0f, 0.15f * rate);
        update();
    }

    void process (float* const* in, float* const* out, int n)
    {
        float* out1 = out[0];
        const int per = period, open = period / 2, stride = period / 8;
        const float u = up, dn = down, tp = top, rl = rel, gz = g0, kq = k, sw = sweep;
        int c = count;
        for (int i = 0; i < n; ++i)
        {
            if (++c >= per)
                c = 0;
            float acc = 0.0f;
            for (int v = 0; v < 8; ++v)
            {
                int place = c + v * stride;
                if (place >= per)
                    place -= per;
                const int gate = place < open ? 1 : 0;
                const float t = (held[v] < gate ? 0.0f : on[v]) + float (gate);
                held[v] = gate;
                on[v] = t;
                off[v] = gate == 0 ? off[v] + 1 : 0;
                const float env = std::max (0.0f, std::min (t * u, std::max (tp - t * dn, 0.6f)) * (1.0f - float (off[v]) * rl));
                const float d = inc[v];
                float p = ph[v] + d;
                p -= std::floor (p);
                ph[v] = p;
                float e = 0.0f;
                if (p < d)
                {
                    const float a = 1.0f - p * r[v];
                    e = -(a * a);
                }
                else if (p > 1.0f - d)
                {
                    const float b = 1.0f + (p - 1.0f) * r[v];
                    e = b * b;
                }
                const float x = 2.0f * p - 1.0f - e;
                const float g = gz * (1.0f + sw * env);
                const float v1 = (s1[v] + g * (x - s2[v])) * (1.0f / (1.0f + g * (g + kq)));
                const float v2 = s2[v] + g * v1;
                s1[v] = 2.0f * v1 - s1[v];
                s2[v] = 2.0f * v2 - s2[v];
                acc += v2 * env;
            }
            out1[i] = acc * 0.2f;
        }
        count = c;
    }
};
using Dsp = Poly8;
