#include <algorithm>
#include <cassert>
#include <chrono>
#include <cmath>
#include <fstream>
#include <iostream>
#include <random>
#include <unordered_set>
#include <vector>

#include "../include/vexdb/distance/cosine_distance.h"
#include "../include/vexdb/index/hnsw_index.h"

using namespace std;

static vector<float> random_vector(int dim, mt19937 &rng) {
    uniform_real_distribution<float> dist(-1.0f, 1.0f);
    vector<float> v(dim);
    for (int i = 0; i < dim; ++i) {
        v[i] = dist(rng);
    }
    return v;
}

static vector<int> brute_force_topk(const vector<VectorEntry> &dataset,
                                      vector<float> &query, int k,
                                      cosine_distance &metric) {
    vector<pair<float, int>> scored;
    scored.reserve(dataset.size());
    for (const auto &entry : dataset) {
        vector<float> data_copy = entry.data;
        float d = metric.compute(query, data_copy);
        scored.push_back({d, static_cast<int>(entry.id)});
    }
    sort(scored.begin(), scored.end());

    vector<int> topk;
    for (int i = 0; i < min(k, static_cast<int>(scored.size())); ++i) {
        topk.push_back(scored[i].second);
    }
    return topk;
}

static double compute_recall(const vector<int> &approx,
                             const vector<int> &exact) {
    unordered_set<int> exact_set(exact.begin(), exact.end());
    int hits = 0;
    for (int id : approx) {
        if (exact_set.count(id)) {
            ++hits;
        }
    }
    return exact.empty() ? 1.0 : static_cast<double>(hits) / exact.size();
}

int main() {
    const int num_vectors = 500;
    const int dim = 256;
    const int num_queries = 20;

    mt19937 rng(12345);
    cosine_distance metric;
    HNSW_index hnsw(/*M=*/16, /*efConstruction=*/100, /*efSearch=*/50, /*seed=*/42);

    // 1. Generate and insert vectors
    vector<VectorEntry> dataset;
    dataset.reserve(num_vectors);
    for (int i = 0; i < num_vectors; ++i) {
        VectorEntry entry;
        entry.id = i;
        entry.data = random_vector(dim, rng);
        entry.metadata = {{"label", "vec_" + to_string(i)}};
        dataset.push_back(entry);
    }

    auto t_ins0 = chrono::high_resolution_clock::now();
    for (int i = 0; i < num_vectors; ++i) {
        hnsw.insert(dataset[i]);
    }
    auto t_ins1 = chrono::high_resolution_clock::now();
    auto insert_ms = chrono::duration_cast<chrono::milliseconds>(t_ins1 - t_ins0).count();

    assert(hnsw.size() == num_vectors);
    cout << "[PASS] Inserted " << hnsw.size() << " vectors (dim=" << dim
         << ") in " << insert_ms << " ms.\n";

    // 2. Exact self-retrieval test
    for (int i = 0; i < 20; ++i) {
        int target_idx = i * (num_vectors / 20);
        vector<int> res = hnsw.search(dataset[target_idx].data, 1);
        assert(res.size() == 1);
        assert(res[0] == dataset[target_idx].id);
    }
    cout << "[PASS] Self-retrieval top-1 exact match on 20/20 sampled vectors.\n";

    // 3. Recall@5 and Recall@10 vs brute force on 20 random queries
    double total_recall_5 = 0.0;
    double total_recall_10 = 0.0;
    long long search_us = 0;

    for (int q = 0; q < num_queries; ++q) {
        vector<float> query = random_vector(dim, rng);

        auto t_s0 = chrono::high_resolution_clock::now();
        vector<int> approx5 = hnsw.search(query, 5);
        vector<int> approx10 = hnsw.search(query, 10);
        auto t_s1 = chrono::high_resolution_clock::now();
        search_us += chrono::duration_cast<chrono::microseconds>(t_s1 - t_s0).count();

        vector<int> exact5 = brute_force_topk(dataset, query, 5, metric);
        assert(approx5.size() == 5);
        total_recall_5 += compute_recall(approx5, exact5);

        vector<int> exact10 = brute_force_topk(dataset, query, 10, metric);
        assert(approx10.size() == 10);
        total_recall_10 += compute_recall(approx10, exact10);
    }

    double avg_recall_5 = total_recall_5 / num_queries;
    double avg_recall_10 = total_recall_10 / num_queries;
    cout << "Average Recall@5:  " << (avg_recall_5 * 100.0) << "%\n";
    cout << "Average Recall@10: " << (avg_recall_10 * 100.0) << "%\n";
    cout << "Search time (" << (num_queries * 2) << " queries): "
         << (search_us / 1000.0) << " ms\n";
    assert(avg_recall_5 >= 0.85);
    assert(avg_recall_10 >= 0.85);
    cout << "[PASS] Recall@5 and Recall@10 >= 85%.\n";

    // 4. Test save & load persistence to disk
    string bin_path = "/tmp/vexdb_hnsw_test.bin";
    hnsw.save(bin_path);
    ifstream check_file(bin_path, ios::binary | ios::ate);
    assert(check_file.is_open());
    auto file_bytes = check_file.tellg();
    assert(file_bytes > 0);
    check_file.close();
    cout << "[PASS] Saved HNSW index to " << bin_path << " (" << file_bytes << " bytes).\n";

    HNSW_index loaded_hnsw;
    loaded_hnsw.load(bin_path);
    assert(loaded_hnsw.size() == num_vectors);

    for (int i = 0; i < 10; ++i) {
        int target_idx = i * 10;
        vector<int> res = loaded_hnsw.search(dataset[target_idx].data, 1);
        assert(res.size() == 1);
        assert(res[0] == dataset[target_idx].id);

        VectorEntry q_entry = dataset[target_idx];
        auto full_res = loaded_hnsw.search(q_entry, 1);
        assert(full_res.size() == 1);
        assert(full_res[0].first.id == dataset[target_idx].id);
        assert(full_res[0].first.metadata == dataset[target_idx].metadata);
    }
    cout << "[PASS] Loaded HNSW index from disk and verified search + metadata round-trip.\n";

    // 5. Test Index polymorphic interface: search(VectorEntry&), update, delete_data, clear_data
    Index *idx = &hnsw;
    VectorEntry query_entry = dataset[0];
    auto entry_results = idx->search(query_entry, 3);
    assert(entry_results.size() == 3);
    assert(entry_results[0].first.id == 0);
    assert(entry_results[0].second < 1e-4f);

    VectorEntry updated_entry = dataset[0];
    updated_entry.data = random_vector(dim, rng);
    idx->update(0, updated_entry);
    assert(idx->size() == num_vectors);
    auto updated_results = idx->search(updated_entry, 1);
    assert(updated_results.size() == 1 && updated_results[0].first.id == 0);

    idx->delete_data(0);
    assert(idx->size() == num_vectors - 1);
    auto after_delete = idx->search(updated_entry, 5);
    for (const auto &item : after_delete) {
        assert(item.first.id != 0);
    }

    idx->clear_data();
    assert(idx->size() == 0);
    assert(idx->search(updated_entry, 5).empty());
    cout << "[PASS] Index interface (search, update, delete_data, clear_data) verified.\n";

    cout << "\nAll HNSW tests passed!\n";
    return 0;
}

