#pragma once
#include "distance.h"
#include <arm_neon.h>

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
            float ans = 0;
            float32x4_t sum0 = vdupq_n_f32(0.0f);
            float32x4_t sum1 = vdupq_n_f32(0.0f);
            for(int i = 0;i + 4 < a.size();i+=4){
                sum0 = vfmaq_f32(sum0, vld1q_f32(&a[i]), vld1q_f32(&b[i]));
                
            }

        }
};