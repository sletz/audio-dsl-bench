// dx_stack6: a six-operator phase modulation voice in the layout of DX7 algorithm 1: operator 2 modulates 1,
// and 6, 5 and 4 in series modulate 3. Operator 6 feeds back the mean of its last two outputs. Every operator
// has a decaying envelope, restarted by a counter. After Chowning 1973.
struct DxStack6
{
    static constexpr int numInputs = 0, numOutputs = 1;

    float freq = 110.0f;
    float index = 1.5f;
    float feedback = 0.6f;
    float decay = 0.5f;
    float rate = 3.0f;
    float sampleRate;
    static constexpr float RATIO[6] = { 1.0f, 2.0f, 1.003f, 3.0f, 0.998f, 7.0f };
    static constexpr float SPEED[6] = { 1.0f, 2.5f, 0.7f, 2.0f, 3.0f, 5.0f };
    float inc[6], fall[6], half;
    int period;
    float ph[6], env[6];
    float fb1, fb2;
    int count;

    void update()
    {
        const float sr = sampleRate;
        for (int k = 0; k < 6; ++k)
        {
            inc[k] = RATIO[k] / sr * freq;
            fall[k] = std::exp (-6.9077554f * (SPEED[k] / (decay * sr)));
        }
        period = int (sr / rate);
        half = 0.5f * feedback;
    }

    void prepare (float rate)
    {
        sampleRate = rate;

        update();
    }

    void process (float* const* in, float* const* out, int n)
    {
        float* out1 = out[0];
        const float ix = index, hf = half;
        const int per = period;
        float f1 = fb1, f2 = fb2;
        int c = count;
        for (int i = 0; i < n; ++i)
        {
            if (++c >= per)
                c = 0;
            float a[6];
            for (int k = 0; k < 6; ++k)
            {
                float p = ph[k] + inc[k];
                p -= std::floor (p);
                ph[k] = p;
                a[k] = 6.2831853071795862f * p;
                env[k] = c == 1 ? 1.0f : env[k] * fall[k];
            }
            const float y6 = std::sin (a[5] + hf * (f1 + f2)) * env[5];
            f2 = f1;
            f1 = y6;
            const float y5 = std::sin (a[4] + ix * y6) * env[4];
            const float y4 = std::sin (a[3] + ix * y5) * env[3];
            const float y3 = std::sin (a[2] + ix * y4) * env[2];
            const float y2 = std::sin (a[1]) * env[1];
            const float y1 = std::sin (a[0] + ix * y2) * env[0];
            out1[i] = (y1 + y3) * 0.25f;
        }
        fb1 = f1; fb2 = f2; count = c;
    }
};
using Dsp = DxStack6;
