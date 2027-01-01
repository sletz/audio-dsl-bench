// marimba: a marimba: filtered noise strikes a bar of 50 modes four times a second, and the bar drives a tube
// made of two delay lines with a lowpass at each end, read by fourth-order Lagrange interpolation (pm.marimba
// of Faust's physmodels.lib).
struct Marimba
{
    static constexpr int numInputs = 0, numOutputs = 1;

    float freq = 220.0f;
    float position = 2.0f;
    float cutoff = 7000.0f;
    float sharpness = 0.25f;
    float sampleRate;
    static constexpr float RATIO[50] = { 1.0f, 3.31356f, 3.83469f, 8.06313f, 9.44778f, 14.1169f, 18.384f, 21.0102f, 26.1775f, 28.9944f, 37.0728f, 37.8703f, 40.0634f, 47.6439f, 51.019f, 52.43f, 58.286f, 63.5486f, 65.3628f, 66.9587f, 74.5301f, 78.692f, 80.8375f, 89.978f, 92.9661f, 95.1914f, 97.4807f, 110.62f, 112.069f, 113.826f, 119.356f, 127.045f, 129.982f, 132.259f, 133.477f, 144.549f, 149.438f, 152.033f, 153.166f, 155.597f, 158.183f, 168.105f, 171.863f, 174.464f, 178.937f, 181.482f, 185.398f, 190.369f, 192.19f, 195.505f };
    static constexpr float MDECAY[50] = { 35.4337246f, 37.6131854f, 38.1260929f, 42.6136516f, 44.2191562f, 50.1954406f, 56.523428f, 60.8952621f, 70.7437413f, 76.9163578f, 98.5626726f, 101.07401f, 108.386483f, 139.065824f, 156.029723f, 163.851687f, 201.793841f, 245.213178f, 262.725667f, 279.384576f, 378.050592f, 450.073757f, 493.607725f, 746.501334f, 861.2646f, 960.661351f, 1077.64119f, 2205.2241f, 2402.37757f, 2670.58263f, 3784.19228f, 6422.10564f, 7984.68024f, 9517.60976f, 10482.2159f, 27798.3895f, 45817.375f, 61048.9441f, 69570.9623f, 93205.2799f, 129789.27f, 595610.983f, 1229488.36f, 2176735.07f, 6991109.4f, 15714330.6f, 76100250.6f, 1834780170.0f, 13190577000.0f, 540786854000000.0f };
    static constexpr float MGAIN[250] = { 1.0f, 0.776725f, 0.625723f, 0.855223f, 0.760159f, 0.698373f, 0.768011f, 0.641127f, 0.244034f, 0.707754f, 0.634013f, 0.247527f, 0.660849f, 0.450396f, 0.567783f, 0.106361f, 0.716814f, 0.66392f, 0.291208f, 0.310599f, 0.801495f, 0.635292f, 0.307435f, 0.874124f, 0.497668f, 0.487088f, 0.459115f, 0.733455f, 0.541818f, 0.441318f, 0.31392f, 0.40309f, 0.685353f, 0.60314f, 0.400552f, 0.453511f, 0.634386f, 0.291547f, 0.131605f, 0.368507f, 0.839907f, 0.60216f, 0.288296f, 0.57967f, 0.0242493f, 0.262746f, 0.368588f, 0.890284f, 0.408963f, 0.556072f, 0.884427f, 0.83211f, 0.612015f, 0.757176f, 0.919477f, 1.0f, 0.827963f, 0.89241f, 0.0357408f, 0.480789f, 0.752872f, 0.0546301f, 0.235937f, 0.362938f, 0.444472f, 0.101751f, 0.703418f, 0.453136f, 0.316629f, 0.490394f, 0.982508f, 0.551622f, 0.602009f, 0.666957f, 0.77683f, 0.905662f, 0.0987197f, 0.402968f, 0.829452f, 0.307645f, 0.64048f, 0.983971f, 0.584205f, 0.650365f, 0.334447f, 0.58357f, 0.540191f, 0.672534f, 0.245712f, 0.687298f, 0.883058f, 0.79295f, 0.600619f, 0.572682f, 0.122612f, 0.388248f, 0.290658f, 0.380255f, 0.290967f, 0.567819f, 0.0737721f, 0.42099f, 0.0786578f, 0.393995f, 0.268983f, 0.260614f, 0.494086f, 0.238026f, 0.0987824f, 0.277879f, 0.440563f, 0.0770212f, 0.450591f, 0.128137f, 0.0368275f, 0.128699f, 0.329605f, 0.374512f, 0.36359f, 0.272594f, 0.379052f, 0.305241f, 0.0741129f, 0.345728f, 0.29935f, 0.221284f, 0.0261391f, 0.293202f, 0.361885f, 0.11433f, 0.239005f, 0.434156f, 0.329583f, 0.21946f, 0.284175f, 0.198555f, 0.431976f, 0.302985f, 1.0f, 0.146221f, 0.140701f, 0.264243f, 0.185997f, 0.426322f, 0.30478f, 0.34399f, 0.19543f, 0.386955f, 0.1876f, 0.172812f, 0.0434115f, 0.303761f, 0.069454f, 0.453943f, 0.832451f, 0.317817f, 0.940601f, 1.0f, 0.180658f, 0.737921f, 0.832297f, 0.402352f, 0.126786f, 0.594398f, 0.485455f, 0.32447f, 0.365102f, 0.777922f, 0.588272f, 0.401353f, 0.610735f, 0.158693f, 0.0746072f, 0.825099f, 0.925459f, 0.65377f, 0.260792f, 0.719384f, 0.559908f, 0.37259f, 0.360035f, 0.622939f, 0.210271f, 0.444595f, 0.311286f, 0.464309f, 0.557231f, 0.52408f, 0.0701056f, 0.320749f, 0.19446f, 0.727609f, 0.522062f, 0.394004f, 0.235035f, 0.395646f, 0.494796f, 0.517318f, 0.109752f, 0.692849f, 0.00632009f, 0.0207583f, 0.00306107f, 0.0637191f, 0.081661f, 0.03511f, 0.127814f, 0.202294f, 0.0764145f, 0.263127f, 0.400199f, 0.267278f, 0.633385f, 1.0f, 0.739902f, 0.413763f, 0.41811f, 0.612715f, 0.672374f, 0.339674f, 0.21172f, 0.459645f, 0.1025f, 0.32589f, 0.148154f, 0.265442f, 0.0974305f, 0.286438f, 0.275213f, 0.109111f, 0.575089f, 0.370283f, 0.29411f, 0.259826f, 0.0648719f, 0.583418f, 0.282663f, 0.182004f, 0.117421f, 0.417727f, 0.16965f, 0.24853f, 0.122819f, 0.185486f, 0.0433618f, 0.373849f, 0.252768f, 0.195103f, 0.0927835f, 0.166543f };
    float th[50], op[50], f2[50], qq[50], gi[50], low[50], band[50];
    float h1, h2, l1, l2, xp, bar, e1, e2, ra, rb, la, lb;
    float gh, ghk, ch, pole, gl, glk, cl, rise;
    uint32_t seed;
    int clock, count, period, w;
    int tap[5];
    float lag[5];
    float up[2048], down[2048];

    void update()
    {
        const float sr = sampleRate;
        const float pi = 3.14159265358979f, twoPi = 6.2831853071795862f;
        const int row = 50 * int (position);
        for (int i = 0; i < 50; ++i)
        {
            const float f = freq * RATIO[i];
            const float sn = std::sin (pi * f / sr);
            const float t2 = th[i] * th[i];
            const float b0 = t2 + sn * sn * (1.0f - t2);
            f2[i] = 4.0f * b0 / op[i];
            qq[i] = th[i] / b0 + 1.0f;
            gi[i] = f < 0.5f * sr - 1.0f ? 11025.0f / sr * op[i] * MGAIN[row + i] / b0 : 0.0f;
        }
        gl = std::tan (std::min (pi * cutoff / sr, 1.5676547f));
        glk = gl + 1.4142135f;
        cl = gl / (gl * glk + 1.0f);
        rise = 1.0f / std::max (1.0f, 0.002f * sr * sharpness);
        const float om = twoPi * freq / sr;
        const float sw = std::sin (om), cw = std::cos (om);
        const float den = 1.0f - 2.0f * pole * cw + pole * pole;
        const float top = 0.9801f * (1.0f - pole) * (1.0f - pole);
        const float rr = top / den;
        const float slope = top * 2.0f * pole * sw / (den * den);
        const float late = 2.0f + 2.0f * std::atan2 (pole * sw, 1.0f - pole * cw) / om + slope * (1.0f - rr) / (rr * twoPi);
        const float dm = (sr / freq - late) * 0.5f - 1.499995f;
        const float fd = 1.499995f + dm - std::floor (dm);
        const int whole = int (std::min (3.0f * sr / 340.0f + 4.0f, std::max (-4.0f, dm)));
        for (int i = 0; i < 5; ++i)
        {
            tap[i] = std::max (0, whole + i);
            float c = 1.0f;
            for (int k = 0; k < 5; ++k)
                if (k != i)
                    c *= (fd - float (k)) / float (i - k);
            lag[i] = c;
        }
    }

    void prepare (float rate)
    {
        sampleRate = rate;
        for (int i = 0; i < 50; ++i)
        {
            th[i] = std::tanh (MDECAY[i] / rate);
            op[i] = (1.0f + th[i]) * (1.0f + th[i]);
        }
        gh = std::tan (31.415926535897932f / rate);
        ghk = gh + 1.4142135f;
        ch = gh / (gh * ghk + 1.0f);
        period = int (0.25f * rate);
        pole = std::pow (0.95f, 44100.0f / rate);
        update();
    }

    void process (float* const* in, float* const* out, int n)
    {
        float* out1 = out[0];
        for (int s = 0; s < n; ++s)
        {
            seed = seed * 1103515245u + 12345u;
            const float nz = float (int32_t (seed)) * 0.0000000004656613f;
            const float t1 = nz - (ghk * h1 + h2);
            const float v1 = h1 + ch * t1;
            const float hp = nz - (1.4142135f * v1 + gh * v1 + h2);
            h1 += 2.0f * ch * t1;
            h2 += 2.0f * gh * v1;
            const float t3 = hp - (glk * l1 + l2);
            const float v2 = l1 + cl * t3;
            const float lp = l2 + gl * v2;
            l1 += 2.0f * cl * t3;
            l2 += 2.0f * gl * v2;
            if (clock == 0)
                count = 1;
            else if (count > 0)
                ++count;
            if (++clock >= period)
                clock = 0;
            const float tt = rise * float (count);
            const float x = lp * std::max (0.0f, std::min (tt, 2.0f - tt));
            const float xin = x + xp;
            xp = x;
            for (int i = 0; i < 50; ++i)
            {
                const float l = low[i] + band[i];
                band[i] += f2[i] * (gi[i] * xin - (low[i] + band[i] * qq[i]));
                low[i] = l;
            }
            float acc = 0.0f;
            for (int i = 0; i < 50; ++i)
                acc += band[i];
            e1 = pole * (e1 + lb - la);
            up[w] = 0.99f * (la + e1);
            float r = 0.0f;
            for (int k = 0; k < 5; ++k)
                r += lag[k] * up[(w - tap[k]) & 2047];
            e2 = pole * (e2 + rb - ra);
            down[w] = bar + 0.99f * (ra + e2);
            float q = 0.0f;
            for (int k = 0; k < 5; ++k)
                q += lag[k] * down[(w - tap[k]) & 2047];
            rb = ra;
            ra = r;
            lb = la;
            la = q;
            bar = 0.02f * acc;
            w = (w + 1) & 2047;
            out1[s] = q * 10.0f;
        }
    }
};
using Dsp = Marimba;
