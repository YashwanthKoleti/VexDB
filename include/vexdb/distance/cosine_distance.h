#include "distance.h"

class cosine_distance: public distance{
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

            return dist/(magnitude(a)*magnitude(b));
        }
};