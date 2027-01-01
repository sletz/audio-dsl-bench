// conv1k: a direct convolution with a fixed response of 1024 points, a decaying noise made by an integer
// formula. Textbook form.
struct Conv1k
{
    static constexpr int numInputs = 1, numOutputs = 1;

    float gain = 0.3f;
    float mix = 0.5f;
    float sampleRate;
    float wet;
    float h[1024];
    float buf[2048];
    int w;

    void update()
    {
        const float sr = sampleRate;
        (void) sr;
        wet = mix * gain;
    }

    void prepare (float rate)
    {
        sampleRate = rate;
        for (int i = 0; i < 1024; ++i)
            h[i] = (float ((i * i * i + 37 * i + 11) % 1021) / 510.0f - 1.0f) * std::exp (-0.005f * float (i));
        update();
    }

    void process (float* const* in, float* const* out, int n)
    {
        const float* in1 = in[0];
        float* out1 = out[0];
        const float we = wet, m = mix;
        int c = w;
        for (int q = 0; q < n; ++q)
        {
            const float x = in1[q];
            buf[c] = x;
            buf[c + 1024] = x;
            const float* now = buf + c + 1024;
            float acc = 0.0f;
            for (int i = 0; i < 1024; ++i)
                acc += h[i] * now[-i];
            c = (c + 1) & 1023;
            out1[q] = x * (1.0f - m) + we * acc;
        }
        w = c;
    }
};
using Dsp = Conv1k;
