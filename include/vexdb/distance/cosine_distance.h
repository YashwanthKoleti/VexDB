#pragma once
#include "distance.h"

class cosine_distance: public Distance{
    public:
        float magnitude(vector<float> &a)
        {
            float sum = 0;
            for(int i = 0;i < a.size();i++)
            {
                sum += a[i]*a[i];
            }

            return sqrt(sum);
        }
        float compute_single_thread(vector<float> &a, vector<float> &b) override
        {
            float dist = 0;
            for(int i = 0;i < a.size();i++)
            {
                dist += (a[i]*b[i]);
            }

            float denom = magnitude(a)*magnitude(b);
            if(denom == 0.0f) return 1.0f;
            return 1.0f - (dist/denom);
        }

    float compute(vector<float>&a, vector<float>&b) override
     {
#ifdef __APPLE__
        vDSP_Length n = static_cast<vDSP_Length>(a.size());
        if(n == 0) return 1.0f;

        float dot = 0.0f;
        float mag_a = 0.0f;
        float mag_b = 0.0f;

        vDSP_dotpr(a.data(), 1, b.data(), 1, &dot, n);
        vDSP_svesq(a.data(), 1, &mag_a, n);
        vDSP_svesq(b.data(), 1, &mag_b, n);

        float denom = sqrtf(mag_a) * sqrtf(mag_b);
        if(denom == 0.0f) return 1.0f;
        return 1.0f - (dot / denom);
#else
        return compute_single_thread(a, b);
#endif
     }
};