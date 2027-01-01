// spring: a spring reverberator after Abel, Berners, Costello and Smith 2006: a feedback delay of 47 ms whose
// loop holds 32 allpasses stretched to four samples, which spread the echoes into chirps, and a one-pole
// lowpass.
struct Spring
{
    static constexpr int numInputs = 1, numOutputs = 1;

    float dispersion = 0.6f;
    float feedback = 0.6f;
    float tone = 4000.0f;
    float mix = 0.5f;
    float sampleRate;
    float k;
    int d;
    float buf[16384];
    float ap[32][4];
    float lp;
    int w;

    void update()
    {
        const float sr = sampleRate;
        k = 1.0f - std::exp (-6.2831853071795862f * tone / sr);
        d = int (std::max (1.0f, std::min (16383.0f, 0.046875f * sr)));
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
        const float g = k, a = dispersion, fb = feedback, m = mix;
        const int dl = d;
        float y = lp;
        int c = w;
        for (int q = 0; q < n; ++q)
        {
            const float x = in1[q];
            float v = buf[(c - dl) & 16383];
            for (int i = 0; i < 32; ++i)
            {
                const float old = ap[i][c & 3];
                const float s = v - a * old;
                ap[i][c & 3] = s;
                v = old + a * s;
            }
            y = g * v + (1.0f - g) * y;
            buf[c] = x - fb * y;
            c = (c + 1) & 16383;
            out1[q] = x * (1.0f - m) + m * y;
        }
        lp = y; w = c;
    }
};
using Dsp = Spring;
