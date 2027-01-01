// hihat6: a hi-hat in the manner of the TR-808 metal voice: six square waves at its six frequencies,
// fi.resonbp, fi.resonhp at 7 kHz and a decaying envelope restarted by a counter. An edge of a square is
// averaged over the sample in which it falls. The phases count in Hz and wrap at the sample rate, so no
// increment is rounded by a division.
struct Hihat6
{
    static constexpr int numInputs = 0, numOutputs = 1;

    float tune = 1.0f;
    float tone = 9000.0f;
    float decay = 0.1f;
    float rate = 8.0f;
    float sampleRate;
    static constexpr float HZ[6] = { 205.3f, 304.4f, 369.6f, 522.7f, 540.0f, 800.0f };
    float inc[6], back[6], r[6];
    float gh, dh, g, d, fall;
    int period;
    float ph[6];
    float b1, b0, h1, h0, env;
    int count;

    void update()
    {
        const float sr = sampleRate;
        for (int k = 0; k < 6; ++k)
        {
            inc[k] = tune * HZ[k];
            back[k] = inc[k] - sr;
            r[k] = 2.0f / inc[k];
        }
        g = std::tan (3.1415926535897932f * tone / sr);
        d = 1.0f / (1.0f + g * (0.5f + g));
        fall = std::exp (-6.9077554f / (decay * sr));
        period = int (sr / rate);
    }

    void prepare (float rate)
    {
        sampleRate = rate;
        gh = 1.25f * std::tan (3.1415926535897932f * 7000.0f / rate);
        dh = 1.0f / (1.0f + gh * (1.0f + 0.64f * gh));
        update();
    }

    void process (float* const* in, float* const* out, int n)
    {
        float* out1 = out[0];
        const float fs = sampleRate, half = 0.5f * fs;
        const float gb = g, db = d, gp = gh, dp = dh, fl = fall;
        const int per = period;
        float s1 = b1, s0 = b0, r1 = h1, r0 = h0, e = env;
        int c = count;
        for (int i = 0; i < n; ++i)
        {
            float acc = 0.0f;
            for (int k = 0; k < 6; ++k)
            {
                float p = ph[k] + inc[k];
                if (p >= fs)
                    p = ph[k] + back[k];
                ph[k] = p;
                if (p < half)
                    acc += std::min (1.0f, p * r[k] - 1.0f);
                else
                    acc -= std::min (1.0f, (p - half) * r[k] - 1.0f);
            }
            const float u = (acc * 0.2f - 0.5f * s1 - (gb * s1 + s0)) * db;
            const float v1 = gb * u + s1;
            const float v0 = gb * v1 + s0;
            s1 = 2.0f * v1 - s1;
            s0 = 2.0f * v0 - s0;
            const float y = (v1 - r1 - 0.64f * (gp * r1 + r0)) * dp;
            const float w1 = gp * y + r1;
            const float w0 = gp * w1 + r0;
            r1 = 2.0f * w1 - r1;
            r0 = 2.0f * w0 - r0;
            if (++c >= per)
                c = 0;
            e = c == 1 ? 1.0f : e * fl;
            out1[i] = y * e;
        }
        b1 = s1; b0 = s0; h1 = r1; h0 = r0; env = e; count = c;
    }
};
using Dsp = Hihat6;
