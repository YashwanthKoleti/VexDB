#pragma once
#include "index.h"
#include <algorithm>
#include <fstream>
#include <ios>
#include <queue>
#include <vector>
#include "../distance/cosine_distance.h"
#include "../types.h"
#include "../storage/storage.h"

using ll = long long;

/*check about static method instead of uisng virtual in distance.h*/
/* check about adding filter
i think it is better to to pass filter int index and output answer, rather than calling index to filter
maybe we can do function overloading with filter as parameter */ 

struct thread_data{
    int id;
    priority_queue<pair<float, ll>> pq;
};

class flat_index: public Index{
    private:
        vector<VectorEntry> table;
        ll size_table = 0;

    public:
        void insert(ll id, VectorEntry &a)
        {
            table.push_back(a);
            size_table++;
        }

        vector<pair<VectorEntry, float>> search(VectorEntry&a, int limit)
        {
            priority_queue<pair<float, ll>> pq;
            cosine_distance dist;
            for(ll i = 0;i < size_table;i++)
            {
                float cosine = dist.compute(table[i].data, a.data);
                pq.push({cosine, i});

                if(pq.size() > limit)
                {
                    pq.pop();
                }
            }

            vector<pair<VectorEntry, float>> result;
            while(!pq.empty())
            {
                result.push_back({table[pq.top().second], pq.top().first});
                pq.pop();
            }

            return result;
        }

        vector<pair<VectorEntry, float>> search_threads(VectorEntry&a, int limit)
        {
            if (limit <= 0 || size_table == 0)
            {
                return {};
            }

            #ifdef _OPENMP
            int num_threads = omp_get_max_threads();
            #else
            int num_threads = 1;
            #endif

            vector<priority_queue<pair<float, ll>>> local_pqs(num_threads);

            #pragma omp parallel
            {
                #ifdef _OPENMP
                int tid = omp_get_thread_num();
                #else
                int tid = 0;
                #endif

                cosine_distance dist;
                auto &local_pq = local_pqs[tid];

                #pragma omp for schedule(static) nowait
                for (ll i = 0; i < size_table; i++)
                {
                    float cosine = dist.compute(table[i].data, a.data);
                    local_pq.push({cosine, i});

                    if (static_cast<int>(local_pq.size()) > limit)
                    {
                        local_pq.pop();
                    }
                }
            }

            priority_queue<pair<float, ll>> pq;
            for (int t = 0; t < num_threads; t++)
            {
                while (!local_pqs[t].empty())
                {
                    pq.push(local_pqs[t].top());
                    local_pqs[t].pop();
                    if (static_cast<int>(pq.size()) > limit)
                    {
                        pq.pop();
                    }
                }
            }

            vector<pair<VectorEntry, float>> result;
            result.reserve(pq.size());
            while (!pq.empty())
            {
                result.push_back({table[pq.top().second], pq.top().first});
                pq.pop();
            }
            reverse(result.begin(), result.end());

            return result;
        }

        int size()
        {
            return size_table;
        }

        void update(ll id, VectorEntry &a)
        {
            for(int i = 0;i < size_table;i++)
            {
                if(id == table[i].id)
                {
                    table[i] = a;
                }
            }
        }

        void clear_data()
        {
            table.clear();
            size_table = 0;
        }

        void delete_data(ll id)
        {
            auto it = table.begin();
            int offset = -1;
            for(ll i = 0;i < size_table;i++)
            {
                if(table[i].id == id)
                {
                    offset = i;
                    break;
                }
            }

            if(offset != -1)
            {
                table.erase(it+offset);
                size_table--;
            }
        }

        void save(string &filename)
        {
            ofstream out(filename,ios::binary);
            write_data(out, size_table);
            for(auto &it: table)
            {
                write_data(out, it);
            }

            out.close();
        }

        void load(string &filename)
        {
            ifstream in(filename, ios::binary);
            read_data(in,size_table);
            table.resize(size_table);

            for(auto &it: table)
            {
                read_data(in, it);
            }

            in.close();
        }
};