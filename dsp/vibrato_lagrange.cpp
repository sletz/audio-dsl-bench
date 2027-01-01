// vibrato_lagrange: a vibrato: a delay around 5 ms moved by a sine and read by third-order Lagrange
// interpolation, de.fdelay3 of Faust's libraries.
struct VibratoLagrange
{
    static constexpr int numInputs = 1, numOutputs = 1;

    float rate = 5.0f;
    float depth = 1.0f;
    float mix = 1.0f;
    float sampleRate;
    float inc, ms;
    float ph;
    float buf[2048];
    int w;

    void update()
    {
        const float sr = sampleRate;
        inc = rate * (1.0f / sr);
        ms = 0.001f * sr;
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
        const float di = inc, dep = depth, scale = ms, m = mix;
        float p = ph;
        int c = w;
        for (int i = 0; i < n; ++i)
        {
            const float x = in1[i];
            p += di;
            p -= std::floor (p);
            buf[c] = x;
            const float dm = (5.0f + dep * std::sin (6.2831853071795862f * p)) * scale - 0.999995f;
            const int id = int (std::max (0.0f, std::min (2044.0f, dm)));
            const float f0 = 0.999995f + (dm - std::floor (dm));
            const float f1 = f0 - 1.0f, f2 = f0 - 2.0f, f3 = f0 - 3.0f;
            const float y = buf[(c - id) & 2047] * (f1 * f2 * f3 * (-1.0f / 6.0f))
                          + buf[(c - id - 1) & 2047] * (f0 * f2 * f3 * 0.5f)
                          + buf[(c - id - 2) & 2047] * (f0 * f1 * f3 * -0.5f)
                          + buf[(c - id - 3) & 2047] * (f0 * f1 * f2 * (1.0f / 6.0f));
            c = (c + 1) & 2047;
            out1[i] = x * (1.0f - m) + m * y;
        }
        ph = p; w = c;
    }
};
using Dsp = VibratoLagrange;
