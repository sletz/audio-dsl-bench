// agc_rms: automatic gain: the level over a sliding RMS window sets a gain, limited and smoothed, that brings
// the signal to a target. Source: textbook; the window is a running sum of squares in wrapping 32-bit
// integers, which does not drift.
struct AgcRms
{
    static constexpr int numInputs = 1, numOutputs = 1;

    float target = -18.0f;
    float window = 0.05f;
    float limit = 24.0f;
    float speed = 0.2f;
    float sampleRate;
    float norm, most, aim, pk;
    float y;
    uint32_t buf[8192];
    uint32_t total;
    int len, w;

    void update()
    {
        const float sr = sampleRate;
        len = std::max (1, std::min (8191, int (window * sr)));
        norm = 1.0f / (262144.0f * float (len));
        most = std::pow (10.0f, 0.05f * limit);
        aim = std::pow (10.0f, 0.05f * target);
        pk = std::exp (-1.0f / (speed * sr));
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
        const float nm = norm, mo = most, ai = aim, k = pk;
        const int l = len;
        float z = y;
        uint32_t t = total;
        int c = w;
        for (int i = 0; i < n; ++i)
        {
            const float x = in1[i];
            t += uint32_t (int (std::min (1.0f, x * x) * 262144.0f));
            buf[c] = t;
            const float rms = std::sqrt (float (int32_t (t - buf[(c - l) & 8191])) * nm);
            c = (c + 1) & 8191;
            const float g = std::min (mo, ai / std::max (1.0e-6f, rms));
            z = (1.0f - k) * g + k * z;
            out1[i] = x * z;
        }
        y = z; total = t; w = c;
    }
};
using Dsp = AgcRms;
