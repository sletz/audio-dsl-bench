// kick808: a bass drum retriggered by a counter: sy.kick, a table sine whose pitch and level follow two linear
// ADSR envelopes, through tanh. The attack is fixed at 5 ms and the gate is open for half of each period.
struct Kick808
{
    static constexpr int numInputs = 0, numOutputs = 1;

    float pitch = 55.0f;
    float click = 0.1f;
    float decay = 0.4f;
    float drive = 2.0f;
    float rate = 2.0f;
    float sampleRate;
    float sine[65536];
    float an, up, rel, fallA, topA, fallP, topP, step;
    int period;
    float on;
    int count, held, off, p, q, pm, qm;

    void update()
    {
        const float sr = sampleRate;
        period = int (sr / rate);
        fallA = 1.0f / std::max (1.0f, decay * sr);
        topA = 1.0f + an * fallA;
        fallP = 1.0f / std::max (1.0f, click * sr);
        topP = 1.0f + an * fallP;
        step = 1.0f / sr * pitch;
    }

    void prepare (float rate)
    {
        sampleRate = rate;
        for (int i = 0; i < 65536; ++i)
            sine[i] = std::sin (float (i) * 6.2831853071795862f / 65536.0f);
        an = std::max (1.0f, 0.005f * rate);
        up = 1.0f / an;
        rel = 1.0f / std::max (1.0f, 0.1f * rate);
        update();
    }

    void process (float* const* in, float* const* out, int n)
    {
        float* out1 = out[0];
        const int per = period, open = period / 2;
        const float u = up, rl = rel, fa = fallA, ta = topA, fp = fallP, tp = topP, st = step, dr = drive;
        float a = on;
        int c = count, h = held, o = off, ph = p, fr = q, m = pm, mq = qm;
        for (int i = 0; i < n; ++i)
        {
            if (++c >= per)
                c = 0;
            const int gate = c < open ? 1 : 0;
            if (h < gate)
                a = 0.0f;
            a += float (gate);
            h = gate;
            o = gate == 0 ? o + 1 : 0;
            const float rise = a * u;
            const float fade = 1.0f - float (o) * rl;
            const float env = std::max (0.0f, std::min (rise, std::max (0.0f, ta - a * fa)) * fade);
            const float bend = std::max (0.0f, std::min (rise, std::max (0.0f, tp - a * fp)) * fade);
            const float inc = (1.0f + bend * 4.0f) * st;
            const float x = 1073741824.0f * (inc - std::round (inc));
            const float whole = std::floor (x);
            const int t = fr + int (16777216.0f * (x - whole));
            fr = t & mq;
            ph = (ph + int (whole) + (t >> 24)) & m;
            m = 1073741823;
            mq = 16777215;
            out1[i] = std::tanh (env * sine[ph >> 14] * dr);
        }
        on = a; count = c; held = h; off = o; p = ph; q = fr; pm = m; qm = mq;
    }
};
using Dsp = Kick808;
