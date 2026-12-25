#pragma once
#include "distance.h"
#ifdef _OPENMP
#include <omp.h>
#endif

class dot_prod: public Distance{
    public:
        float compute(vector<float> &a, vector<float> &b)
        {
            float dist = 0;
            for(int i = 0;i < a.size();i++)
            {
                dist += (a[i]*b[i]);
            }

            return 1.0f - (dist);
        }

        float compute_fast(vector<float> &a, vector<float> &b)
        {
            float dist = 0;
            
            #pragma omp parallel for reduction(+:dist)
            for(int i = 0;i < a.size();i++)
            {
                dist += a[i]*b[i];
            }

            return 1.0f - dist;
        }
};