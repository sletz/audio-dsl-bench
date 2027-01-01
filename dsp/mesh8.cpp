// mesh8: a square membrane of eight by eight points with fixed edges, moved by finite differences. The input
// pushes one point and the output listens at another.
struct Mesh8
{
    static constexpr int numInputs = 1, numOutputs = 1;

    float tension = 0.25f;
    float loss = 0.999f;
    float sampleRate;
    float u[100], v[100];

    void update()
    {
        const float sr = sampleRate;
        (void) sr;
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
        const float ls = loss, ten = tension;
        for (int s = 0; s < n; ++s)
        {
            float next[64];
            for (int r = 0; r < 8; ++r)
                for (int c = 0; c < 8; ++c)
                {
                    const int i = r * 10 + c + 11;
                    const float a = u[i];
                    next[r * 8 + c] = a + ls * (a - v[i]) + ten * (u[i - 10] + u[i + 10] + u[i - 1] + u[i + 1] - 4.0f * a);
                }
            next[19] += 0.1f * in1[s];
            for (int r = 0; r < 8; ++r)
                for (int c = 0; c < 8; ++c)
                {
                    const int i = r * 10 + c + 11;
                    v[i] = u[i];
                    u[i] = next[r * 8 + c];
                }
            out1[s] = next[45];
        }
    }
};
using Dsp = Mesh8;
