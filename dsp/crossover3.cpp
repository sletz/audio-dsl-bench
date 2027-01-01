// crossover3: a three-band crossover of fourth-order Linkwitz-Riley filters with an allpass that keeps the
// bands in phase. It has seven state-variable sections. Faust's fi.crossover3LR4.
struct Crossover3
{
    static constexpr int numInputs = 1, numOutputs = 3;

    float low = 300.0f;
    float high = 3000.0f;
    float sampleRate;
    static constexpr float ROOT2 = 1.4142135624f;
    static constexpr float TWO_ROOT2 = 2.8284271247f;
    float gl, cl, nl, gh, ch, nh;
    float p1;
    float q1;
    float p2;
    float q2;
    float p3;
    float q3;
    float p4;
    float q4;
    float p5;
    float q5;
    float p6;
    float q6;
    float p7;
    float q7;

    void update()
    {
        const float sr = sampleRate;
        gl = std::tan (std::max (0.0f, std::min (3.1415926535897932f * low / sr, 0.499f * 3.1415926535897932f)));
        cl = gl + ROOT2;
        nl = 1.0f / (1.0f + gl * cl);
        gh = std::tan (std::max (0.0f, std::min (3.1415926535897932f * high / sr, 0.499f * 3.1415926535897932f)));
        ch = gh + ROOT2;
        nh = 1.0f / (1.0f + gh * ch);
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
        float* out3 = out[2];
        const float gl = this->gl;
        const float cl = this->cl;
        const float nl = this->nl;
        const float gh = this->gh;
        const float ch = this->ch;
        const float nh = this->nh;
        float p1 = this->p1;
        float q1 = this->q1;
        float p2 = this->p2;
        float q2 = this->q2;
        float p3 = this->p3;
        float q3 = this->q3;
        float p4 = this->p4;
        float q4 = this->q4;
        float p5 = this->p5;
        float q5 = this->q5;
        float p6 = this->p6;
        float q6 = this->q6;
        float p7 = this->p7;
        float q7 = this->q7;
        for (int i = 0; i < n; ++i)
        {
            const float x = in1[i];
            const float h1 = (x - cl * p1 - q1) * nl;
            const float u1 = gl * h1 + p1;
            const float v1 = gl * u1 + q1;
            p1 = u1 + gl * h1;
            q1 = v1 + gl * u1;
            const float r1 = x - ROOT2 * u1 - v1;
            const float h2 = (v1 - cl * p2 - q2) * nl;
            const float u2 = gl * h2 + p2;
            const float v2 = gl * u2 + q2;
            p2 = u2 + gl * h2;
            q2 = v2 + gl * u2;
            const float h3 = (r1 - cl * p3 - q3) * nl;
            const float u3 = gl * h3 + p3;
            const float v3 = gl * u3 + q3;
            p3 = u3 + gl * h3;
            q3 = v3 + gl * u3;
            const float r3 = r1 - ROOT2 * u3 - v3;
            const float h4 = (v2 - ch * p4 - q4) * nh;
            const float u4 = gh * h4 + p4;
            const float v4 = gh * u4 + q4;
            p4 = u4 + gh * h4;
            q4 = v4 + gh * u4;
            out1[i] = v2 - TWO_ROOT2 * u4;
            const float h5 = (r3 - ch * p5 - q5) * nh;
            const float u5 = gh * h5 + p5;
            const float v5 = gh * u5 + q5;
            p5 = u5 + gh * h5;
            q5 = v5 + gh * u5;
            const float r5 = r3 - ROOT2 * u5 - v5;
            const float h6 = (v5 - ch * p6 - q6) * nh;
            const float u6 = gh * h6 + p6;
            const float v6 = gh * u6 + q6;
            p6 = u6 + gh * h6;
            q6 = v6 + gh * u6;
            out2[i] = v6;
            const float h7 = (r5 - ch * p7 - q7) * nh;
            const float u7 = gh * h7 + p7;
            const float v7 = gh * u7 + q7;
            p7 = u7 + gh * h7;
            q7 = v7 + gh * u7;
            out3[i] = r5 - ROOT2 * u7 - v7;
        }
        this->p1 = p1;
        this->q1 = q1;
        this->p2 = p2;
        this->q2 = q2;
        this->p3 = p3;
        this->q3 = q3;
        this->p4 = p4;
        this->q4 = q4;
        this->p5 = p5;
        this->q5 = q5;
        this->p6 = p6;
        this->q6 = q6;
        this->p7 = p7;
        this->q7 = q7;
    }
};
using Dsp = Crossover3;
