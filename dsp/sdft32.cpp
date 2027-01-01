// sdft32: a sliding DFT: the lowest 32 bins of a 64-point transform updated every sample, each pole a little
// inside the unit circle. The output is the magnitude of a band of bins under a triangular weight (Jacobsen
// and Lyons 2003).
struct Sdft32
{
    static constexpr int numInputs = 1, numOutputs = 1;

    float centre = 8.0f;
    float width = 4.0f;
    float sampleRate;
    float re[32], im[32], c[32], s[32], g[32];
    float old;
    float buf[64];
    int w;

    void update()
    {
        const float sr = sampleRate;
        (void) sr;
        for (int k = 0; k < 32; ++k)
            g[k] = std::max (0.0f, 1.0f - std::fabs (float (k) - centre) / width);
    }

    void prepare (float rate)
    {
        sampleRate = rate;
        for (int k = 0; k < 32; ++k)
        {
            c[k] = 0.9995f * std::cos (6.2831853071795862f * float (k) / 64.0f);
            s[k] = 0.9995f * std::sin (6.2831853071795862f * float (k) / 64.0f);
        }
        old = std::pow (0.9995f, 64.0f);
        update();
    }

    void process (float* const* in, float* const* out, int n)
    {
        const float* in1 = in[0];
        float* out1 = out[0];
        int pos = w;
        for (int i = 0; i < n; ++i)
        {
            const float x = in1[i];
            const float d = x - old * buf[pos];
            buf[pos] = x;
            pos = (pos + 1) & 63;
            float acc = 0.0f;
            for (int k = 0; k < 32; ++k)
            {
                const float a = re[k] + d, b = im[k];
                const float p = c[k] * a - s[k] * b;
                const float q = s[k] * a + c[k] * b;
                re[k] = p;
                im[k] = q;
                acc += g[k] * (p * p + q * q);
            }
            out1[i] = std::sqrt (acc) * 0.03125f;
        }
        w = pos;
    }
};
using Dsp = Sdft32;
