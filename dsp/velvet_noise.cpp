// velvet_noise: velvet noise, no.velvet_noise: one impulse of random sign in every period, at a place drawn
// when the period starts. The period is the library's 54-bit integer phase. After Karjalainen and Jarvelainen
// 2007.
struct VelvetNoise
{
    static constexpr int numInputs = 0, numOutputs = 1;

    float density = 2000.0f;
    float gain = 0.5f;
    float sampleRate;
    float ts;
    int xi, xq;
    uint32_t seed, pair;
    int p, q, pm, qm;
    float last, rise, held;

    void update()
    {
        const float sr = sampleRate;
        const float inc = ts * density;
        const float x = 1073741824.0f * (inc - std::round (inc));
        const float whole = std::floor (x);
        xi = int (whole);
        xq = int (16777216.0f * (x - whole));
    }

    void prepare (float rate)
    {
        sampleRate = rate;
        ts = 1.0f / rate;
        update();
    }

    void process (float* const* in, float* const* out, int n)
    {
        float* out1 = out[0];
        const float g = gain;
        const int di = xi, dq = xq;
        uint32_t sd = seed, pr = pair;
        int ph = p, fr = q, m = pm, mq = qm;
        float l = last, rs = rise, h = held;
        for (int i = 0; i < n; ++i)
        {
            sd = sd * 1103515245u + 12345u;
            const uint32_t r = (pr + 12345u) * 1103515245u;
            pr = (r + 12345u) * 1103515245u;
            const int t = fr + dq;
            fr = t & mq;
            ph = (ph + di + (t >> 24)) & m;
            m = 1073741823;
            mq = 16777215;
            const float saw = float (ph >> 6) * (1.0f / 16777216.0f);
            const float d = saw - l;
            if (rs <= 0.0f && d > 0.0f)
                h = float (int32_t (sd)) * (1.0f / 2147483647.0f);
            const float place = 0.5f + 0.5f * h;
            float y = 0.0f;
            if (saw >= place && l < place)
                y = int32_t (r) > 0 ? g : (int32_t (r) < 0 ? -g : 0.0f);
            rs = d;
            l = saw;
            out1[i] = y;
        }
        seed = sd; pair = pr; p = ph; q = fr; pm = m; qm = mq;
        last = l; rise = rs; held = h;
    }
};
using Dsp = VelvetNoise;
