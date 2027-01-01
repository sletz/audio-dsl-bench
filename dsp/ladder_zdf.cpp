// ladder_zdf: the linear four-pole ladder low-pass filter with its feedback solved without a delay. Faust's
// ve.moogLadder.
struct LadderZdf
{
    static constexpr int numInputs = 1, numOutputs = 1;

    float cutoff = 0.5f;
    float q = 8.0f;
    float sampleRate;
    static constexpr float ROOT_HALF = 0.7071067812f;
    float g, k, norm, c1, c2, c3, c4;
    float s1;
    float s2;
    float s3;
    float s4;

    void update()
    {
        const float sr = sampleRate;
        const float w = std::tan (3.1415926535897932f * 2.0f * std::pow (10.0f, 3.0f * cutoff + 1.0f) / sr);
        g = w / (1.0f + w);
        k = 4.0f * (q - ROOT_HALF) / (25.0f - ROOT_HALF);
        norm = 1.0f / (1.0f + k * g * g * g * g);
        c4 = 1.0f - g;
        c3 = g * c4;
        c2 = g * c3;
        c1 = g * c2;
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
        const float g = this->g;
        const float k = this->k;
        const float norm = this->norm;
        const float c1 = this->c1;
        const float c2 = this->c2;
        const float c3 = this->c3;
        const float c4 = this->c4;
        float s1 = this->s1;
        float s2 = this->s2;
        float s3 = this->s3;
        float s4 = this->s4;
        for (int i = 0; i < n; ++i)
        {
            const float u = (in1[i] - k * (c1 * s1 + c2 * s2 + c3 * s3 + c4 * s4)) * norm;
            const float v1 = g * (u - s1);
            const float y1 = v1 + s1;
            const float v2 = g * (y1 - s2);
            const float y2 = v2 + s2;
            const float v3 = g * (y2 - s3);
            const float y3 = v3 + s3;
            const float v4 = g * (y3 - s4);
            const float y4 = v4 + s4;
            s1 = v1 + y1;
            s2 = v2 + y2;
            s3 = v3 + y3;
            s4 = v4 + y4;
            out1[i] = y4;
        }
        this->s1 = s1;
        this->s2 = s2;
        this->s3 = s3;
        this->s4 = s4;
    }
};
using Dsp = LadderZdf;
