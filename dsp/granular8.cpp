// granular8: a granulator after Roads 1988: eight overlapping grains read a live buffer. A grain takes its
// place at random, its length and its speed when it starts, is read with linear interpolation and shaped by a
// Hann table.
struct Granular8
{
    static constexpr int numInputs = 1, numOutputs = 1;

    float size = 100.0f;
    float pitch = 1.5f;
    float spread = 200.0f;
    float mix = 0.7f;
    float sampleRate;
    float ms;
    int hop;
    float buf[65536];
    float hann[1024];
    float pos[8], slide[8], scale[8];
    int age[8];
    uint32_t seed;
    int count, turn, w;

    void update()
    {
        const float sr = sampleRate;
        ms = 0.001f * sr;
        hop = int (std::max (1.0f, size * (0.125f * ms) + 0.5f));
    }

    void prepare (float rate)
    {
        sampleRate = rate;
        for (int i = 0; i < 1024; ++i)
            hann[i] = 0.5f - 0.5f * std::cos (6.2831853071795862f * float (i) / 1024.0f);
        update();
    }

    void process (float* const* in, float* const* out, int n)
    {
        const float* in1 = in[0];
        float* out1 = out[0];
        const float m = mix, wet = mix * 0.5f;
        const int h = hop;
        uint32_t r = seed;
        int c = w, t = count;
        for (int i = 0; i < n; ++i)
        {
            const float x = in1[i];
            buf[c] = x;
            r = r * 1103515245u + 12345u;
            if (++t >= h)
            {
                t = 0;
                turn = (turn + 1) & 7;
                const float noise = float (int32_t (r)) * (1.0f / 2147483647.0f);
                pos[turn] = 1.0f + (0.5f + 0.5f * noise) * (spread * ms) + 8.0f * float (h) * std::max (0.0f, pitch - 1.0f);
                slide[turn] = 1.0f - pitch;
                scale[turn] = 128.0f / float (h);
                age[turn] = 0;
            }
            float acc = 0.0f;
            for (int k = 0; k < 8; ++k)
            {
                const float a = float (age[k]);
                const float d = std::max (0.0f, std::min (65000.0f, pos[k] + a * slide[k]));
                const int id = int (d);
                const float fr = d - float (id);
                acc += (buf[(c - id) & 65535] * (1.0f - fr) + buf[(c - id - 1) & 65535] * fr) * hann[int (std::min (1023.0f, a * scale[k])) & 1023];
                ++age[k];
            }
            c = (c + 1) & 65535;
            out1[i] = x * (1.0f - m) + wet * acc;
        }
        seed = r; count = t; w = c;
    }
};
using Dsp = Granular8;
