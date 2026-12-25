#pragma once
#include "distance.h"

class dot_prod: public Distance{
    public:
        float compute_single_thread(vector<float> &a, vector<float> &b) override
        {
            float dist = 0;
            for(int i = 0;i < a.size();i++)
            {
                dist += (a[i]*b[i]);
            }

            return 1.0f - (dist);
        }

        float compute(vector<float> &a, vector<float> &b) override
        {
#ifdef __APPLE__
            vDSP_Length n = static_cast<vDSP_Length>(a.size());
            if(n == 0) return 1.0f;

            float dist = 0.0f;
            vDSP_dotpr(a.data(), 1, b.data(), 1, &dist, n);
            return 1.0f - dist;
#else
            return compute_single_thread(a, b);
#endif
        }
};