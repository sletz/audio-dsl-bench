// lorenz: the Lorenz system integrated by Euler steps, x and y as a stereo pair. speed is the system's time
// per second. The system is chaotic and two roundings drift apart, so the state is restarted every 4096
// samples. Lorenz 1963.
struct Lorenz
{
    static constexpr int numInputs = 0, numOutputs = 2;

    float speed = 50.0f;
    float sigma = 10.0f;
    float rho = 28.0f;
    float beta = 2.6666667f;
    float sampleRate;
    float dt, ds;
    float x, y, z;
    int count;

    void update()
    {
        const float sr = sampleRate;
        dt = 1.0f / sr * speed;
        ds = 1.0f / sr * (speed * sigma);
    }

    void prepare (float rate)
    {
        sampleRate = rate;

        update();
    }

    void process (float* const* in, float* const* out, int n)
    {
        float* out1 = out[0];
        float* out2 = out[1];
        const float d = dt, e = ds, r = rho, b = beta;
        float a = x, c = y, f = z;
        int k = count;
        for (int i = 0; i < n; ++i)
        {
            k = (k + 1) & 4095;
            if (k == 1)
            {
                a = 1.0f;
                c = 1.0f;
                f = r - 1.0f;
            }
            else
            {
                const float na = a + e * (c - a);
                const float nc = c + d * (a * (r - f) - c);
                const float nf = f + d * (a * c - b * f);
                a = na;
                c = nc;
                f = nf;
            }
            out1[i] = a * 0.04f;
            out2[i] = c * 0.04f;
        }
        x = a; y = c; z = f; count = k;
    }
};
using Dsp = Lorenz;
