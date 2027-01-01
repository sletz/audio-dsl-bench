// chorus3: a stereo chorus: three taps of one delay line, each moved by a sine a third of a cycle from the
// next, read with linear interpolation.
struct Chorus3
{
    static constexpr int numInputs = 1, numOutputs = 2;

    float rate = 0.7f;
    float delay = 15.0f;
    float depth = 3.0f;
    float mix = 0.5f;
    float sampleRate;
    float inc, ms;
    float ph;
    float buf[4096];
    int w;

    void update()
    {
        const float sr = sampleRate;
        inc = rate / sr;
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
        float* out2 = out[1];
        const float d0 = delay, dep = depth, m = mix, di = inc, scale = ms;
        float p = ph;
        int c = w;
        for (int i = 0; i < n; ++i)
        {
            const float x = in1[i];
            p += di;
            p -= std::floor (p);
            buf[c] = x;
            float t[3];
            for (int k = 0; k < 3; ++k)
            {
                const float d = (d0 + dep * std::sin (6.2831853071795862f * (p + float (k) / 3.0f))) * scale;
                const int id = int (std::max (0.0f, std::min (4000.0f, d)));
                const float fr = d - float (id);
                t[k] = buf[(c - id) & 4095] * (1.0f - fr) + buf[(c - id - 1) & 4095] * fr;
            }
            c = (c + 1) & 4095;
            out1[i] = x * (1.0f - m) + m * (t[0] + 0.5f * t[1]);
            out2[i] = x * (1.0f - m) + m * (t[2] + 0.5f * t[1]);
        }
        ph = p; w = c;
    }
};
using Dsp = Chorus3;
