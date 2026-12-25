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
        float compute(vector<float> &a, vector<float> &b)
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

    float compute_fast(vector<float>&a, vector<float>&b)
     {
        float dist = 0;
        float mag_a = 0;
        float mag_b = 0;
        
        #pragma omp parallel for reduction(+:dist, mag_a, mag_b)
        for(int i = 0;i < a.size();i++)
        {
            dist += a[i]*b[i];
            mag_a += a[i]*a[i];
            mag_b += b[i]*b[i];
        }

        float denom = sqrt(mag_a)*sqrt(mag_b);
        if(denom == 0.0f) return 1.0f;
        return 1.0f - (dist/denom);
     }
};