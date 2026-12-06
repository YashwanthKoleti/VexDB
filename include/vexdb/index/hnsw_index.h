#pragma once
#include "index.h"
#include <queue>
#include <unordered_map>
#include <vector>
#include "../types.h"
#include "../distance/distance.h"

using ll = long long;

struct Node{
    int id;
    vector<vector<int>> neighbours;
};

class HNSW_index: public Index{
    private:
        int max_level;
        vector<int> max_connections;
        ll entry_point;
        
        vector<VectorEntry> table_data;
        vector<Node> nodes;

        //id to index mapping
        unordered_map<ll, ll> id_to_index;
        vector<vector<ll>> graph;

        std::mt19937 rng_;
        int random_level();

        vector<int> search_level(vector<float>&a, int layer, int ef){}
        vector<int> neighbours_simple(vector<float>&a, int id, int layer, int M){}
        vector<int> neighbours_heuristic(vector<float>&a, int id, int M){}
        float distance(vector<float>&a, int id){}

    public:
        vector<int> search(vector<float>&a, int limit){}
        void insert(VectorEntry&a){}
};