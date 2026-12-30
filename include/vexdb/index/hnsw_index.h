#pragma once
#include "index.h"
#include <algorithm>
#include <cmath>
#include <cstdint>
#include <fstream>
#include <functional>
#include <limits>
#include <memory>
#include <queue>
#include <random>
#include <set>
#include <unordered_map>
#include <vector>
#include "../types.h"
#include "../storage/storage.h"
// #include "../distance/distance.h"
#include "../distance/distance.h"
#include "../distance/cosine_distance.h"
#include "../distance/l2_distance.h"
#include "../distance/dot_prod.h"

using ll = long long;

struct Node{
    int id;
    vector<vector<int>> neighbours;
};

class HNSW_index: public Index{
    private:

    //    Distance dist; cant use it as it is a abstract class making it interface not a concrete type
    // In C++, you cannot declare a variable or class field of an abstract type by value (Distance dist;) because:

    // Distance::compute has no implementation.
    // The compiler needs to know the exact size and concrete type of a by-value field inside HNSW_index (and different subclasses could have different sizes).

        unique_ptr<Distance> dist;

        int M_;
        int max_level;
        vector<int> max_connections;
        int entry_point_;
        vector<int> entry_points;

        float mL;
        int efConstruction_;
        int efSearch_;
        
        vector<VectorEntry> table_data;
        vector<Node> nodes;

        //id to index mapping
        unordered_map<ll, ll> id_to_index;
        vector<vector<ll>> graph;

        std::mt19937 rng_;
        int random_level() {
            std::uniform_real_distribution<double> uniform(0.0, 1.0);
            double r = std::max(uniform(rng_), 1e-9);
            int level = static_cast<int>(-std::log(r) * mL);
            return level;
        }

        template <typename Container>
        vector<pair<float, int>> max_min_dist(vector<float>&query, Container&idxs)
        {
            float max_dist = -1.0f;
            int max_idx = -1;

            float min_dist = std::numeric_limits<float>::max();
            int min_idx = -1;

            for(int i:idxs)
            {
                float d = distance(query, i);
                if(d > max_dist)
                {
                    max_dist = d;
                    max_idx = i;
                }

                if(d < min_dist)
                {
                    min_dist = d;
                    min_idx = i;
                }
            }

            return {{min_dist, min_idx}, {max_dist, max_idx}};
        }

        vector<int> search_level(vector<float>&query, vector<int>candidates, int layer, int ef);
        vector<int> neighbours_simple(vector<float>&a, vector<int> C, int M);
        vector<int> neighbours_heuristic(vector<float>&a, vector<int> C, int M, int layer, bool extendCandidates = false, bool keepPrunedConnections = true);
        void update_graph(VectorEntry& q, int efConstruction);
        float distance(vector<float>&a, int id);
        float distance(int id, vector<float>&a);
        float distance(vector<float>&a, vector<float>&b);
        float distance(int idx1, int idx2);

        void save_node(ofstream &out, Node& node);
        void load_node(ifstream &in, Node& node);
    public:
        HNSW_index(DistanceMetric metric, int M = 16, int efConstruction = 200, int efSearch = 50, unsigned int seed = 42)
            : M_(M),
              max_level(-1),
              entry_point_(-1),
              mL(1.0f / std::log(static_cast<float>(std::max(M, 2)))),
              efConstruction_(efConstruction),
              efSearch_(efSearch),
              rng_(seed)
              {
                //make sure both class names and enrum names are different otherwise, it might lead to ambiguity error
                switch (metric) {
                    case DistanceMetric::cosine:
                        dist = std::unique_ptr<Distance>(new cosine_distance());
                        break;
                    case DistanceMetric::l2:
                        dist = std::unique_ptr<Distance>(new l2_distance());
                        break;
                    case DistanceMetric::dot_product:
                        dist = std::unique_ptr<Distance>(new dot_prod());
                        break;
                    default:
                        dist = std::unique_ptr<Distance>(new cosine_distance());
                        break;
                }
              }

        HNSW_index(int M = 16, int efConstruction = 200, int efSearch = 50, unsigned int seed = 42)
            : HNSW_index(DistanceMetric::cosine, M, efConstruction, efSearch, seed) {}

        vector<int> search(vector<float>&query, int limit);
        void insert(VectorEntry&a);

        // Index interface overrides
        void insert(ll id, VectorEntry& a) override;
        vector<pair<VectorEntry, float>> search(VectorEntry& a, int limit) override;
        void update(ll id, VectorEntry& a) override;
        void delete_data(ll id) override;
        void clear_data() override;
        int size() override;

        void save(string &filename) override;
        void load(string &filename) override;
};