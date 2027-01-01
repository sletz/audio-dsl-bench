// gru8: a recurrent amplifier model: one gated recurrent unit of eight cells, a linear output and the input
// added back (Wright et al. 2019). The weights are untrained: fixed pseudo-random numbers.
struct Gru8
{
    static constexpr int numInputs = 1, numOutputs = 1;

    float drive = 2.0f;
    float level = 0.5f;
    float sampleRate;
    static constexpr float WZ[8] = { -0.0943f, 0.6785f, -0.7547f, 1.3474f, -0.7878f, 0.5265f, -0.5572f, 0.3513f };
    static constexpr float WR[8] = { 0.0716f, -1.0792f, -0.7855f, -0.5665f, -0.0702f, 0.4188f, 1.1299f, -0.2203f };
    static constexpr float WC[8] = { 1.4872f, 1.1518f, -0.2608f, -0.717f, 0.7819f, 0.3466f, 2.0318f, 0.3271f };
    static constexpr float UZ[64] = { -0.0536f, 0.0909f, -0.5001f, 0.325f, -0.2805f, 0.2938f, 0.1076f, -0.0244f, 0.1557f, -0.4312f, -0.015f, -0.2114f, 0.1572f, 0.3685f, -0.6749f, -0.3584f, 0.2555f, 0.6728f, 0.0448f, -0.5204f, 0.459f, 0.0949f, -0.2938f, -0.106f, -0.0838f, -0.303f, -0.473f, 0.36f, 0.0796f, 0.2371f, -0.2308f, 0.2582f, 0.2658f, 0.0094f, -0.0333f, 0.6368f, -0.1796f, -0.212f, -0.4375f, -0.5035f, -0.0079f, -0.1741f, -0.0662f, -0.5555f, 0.5336f, 0.3391f, 0.1417f, 0.1979f, -0.1625f, 0.3077f, -0.1733f, -0.4537f, -0.683f, 0.3148f, 0.1341f, -1.0718f, 0.4069f, 0.0934f, 0.0903f, -0.0929f, 0.1854f, -0.1904f, 0.2951f, -0.1002f };
    static constexpr float UR[64] = { -0.4363f, -0.0425f, 0.3837f, -0.5753f, -0.0498f, 0.2062f, 0.1972f, 0.3623f, -0.1249f, -0.1329f, -0.1699f, 0.047f, -0.5626f, -0.2567f, 0.4865f, -0.609f, 0.2323f, 0.0594f, 0.5158f, 0.4114f, -0.2638f, -0.1071f, -0.1021f, -0.1928f, -0.3378f, -0.799f, -0.0599f, -0.319f, -0.0515f, -0.3812f, 0.7816f, 0.524f, 0.2042f, -0.1851f, 0.3101f, 0.3394f, -0.0596f, -0.0538f, -0.1312f, -0.1849f, -0.1414f, -0.0244f, 0.1765f, 0.2022f, 0.4433f, 0.7938f, -0.1371f, 0.4941f, -0.2218f, 0.3021f, -0.0755f, -0.1158f, 0.2951f, 0.2018f, 0.1839f, 0.0191f, -0.243f, -0.0459f, -0.4238f, -0.3879f, 0.1924f, 0.17f, 0.1179f, 0.1265f };
    static constexpr float UC[64] = { 0.0315f, 0.1499f, -0.2836f, -0.1745f, 0.5509f, -0.1251f, -0.3167f, 0.7106f, 0.2942f, -0.1587f, 0.0436f, 0.2638f, 0.405f, 0.0911f, 0.3252f, 0.1246f, -0.0039f, 0.1102f, 0.1234f, 0.5834f, 0.0257f, -0.4527f, -0.0628f, -0.062f, 0.2154f, -0.2324f, -0.1141f, 0.2254f, 0.4185f, -0.0739f, 0.0605f, 0.2574f, 0.1338f, -0.2844f, -0.0014f, -0.3721f, 0.2767f, -0.1493f, 0.0635f, -0.3553f, 0.1419f, -0.1528f, 0.3241f, -0.6125f, -0.1762f, 0.0046f, -0.2283f, 0.235f, -0.1335f, -0.3941f, 0.0463f, -0.0425f, -0.3628f, -0.2257f, 0.1042f, -0.0597f, 0.0154f, 0.0812f, 0.2277f, -0.1848f, -0.1268f, -0.0809f, 0.1772f, -0.3217f };
    static constexpr float BZ[8] = { 1.1104f, 0.5627f, 0.2699f, -0.138f, 0.3208f, -0.4832f, 0.6457f, 0.2302f };
    static constexpr float BR[8] = { 0.2259f, 0.4666f, 0.2356f, 0.1387f, -0.349f, -0.2132f, -0.3581f, 0.4512f };
    static constexpr float BC[8] = { 0.0814f, 0.0831f, 0.2584f, 0.1004f, 0.1544f, -0.1294f, 0.0741f, -0.0219f };
    static constexpr float V[8] = { -0.3857f, 0.3091f, -0.1723f, 0.5655f, -0.3305f, 0.0753f, -0.0266f, -0.1164f };
    float h[8];

    void update()
    {
        const float sr = sampleRate;
        (void) sr;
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
        const float dr = drive, lv = level;
        for (int s = 0; s < n; ++s)
        {
            const float x = in1[s] * dr;
            float next[8];
            for (int i = 0; i < 8; ++i)
            {
                float az = BZ[i] + WZ[i] * x, ar = BR[i] + WR[i] * x, ac = 0.0f;
                for (int j = 0; j < 8; ++j)
                {
                    az += UZ[i * 8 + j] * h[j];
                    ar += UR[i * 8 + j] * h[j];
                    ac += UC[i * 8 + j] * h[j];
                }
                const float z = 1.0f / (1.0f + std::exp (-az));
                const float r = 1.0f / (1.0f + std::exp (-ar));
                const float c = std::tanh (BC[i] + WC[i] * x + r * ac);
                next[i] = (1.0f - z) * c + z * h[i];
            }
            float y = x;
            for (int i = 0; i < 8; ++i)
            {
                h[i] = next[i];
                y += V[i] * next[i];
            }
            out1[s] = y * lv;
        }
    }
};
using Dsp = Gru8;
