#include "index.h"
#include <queue>
#include "../distance/cosine_distance.h"

using ll = long long;

/*check about static method instead of uisng virtual in distance.h*/

class flat_index: public Index{
    private:
        vector<pair<ll,vector<float>>> table;
        ll size_table;

    public:
        void insert(ll id, vector<float>&a)
        {
            table.push_back({id,a});
            size_table++;
        }

        vector<pair<vector<float>, float>> search(vector<float>&a, int limit)
        {
            priority_queue<pair<float, ll>> pq;
            cosine_distance dist;
            for(ll i = 0;i < size_table;i++)
            {
                float cosine = dist.compute(table[i].second, a);
                pq.push({cosine, i});

                if(pq.size() > limit)
                {
                    pq.pop();
                }
            }

            vector<pair<vector<float>, float>> result;
            while(!pq.empty())
            {
                result.push_back({table[pq.top().second].second, pq.top().first});
                pq.pop();
            }

            return result;
        }
};