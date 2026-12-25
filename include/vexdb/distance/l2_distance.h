#pragma once
#include "distance.h"

class l2_distance: public Distance{
    public:
    float compute(vector<float>&a, vector<float>&b)
     {
        float dist = 0;
        for(int i = 0;i < a.size();i++)
        {
            dist += (a[i]-b[i])*(a[i]-b[i]);
        }

        return dist;
     }
};