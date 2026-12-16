#include <algorithm>
#include <cassert>
#include <cmath>
#include <fstream>
#include <iostream>
#include <random>
#include <unordered_set>
#include <vector>

#include "../include/vexdb/distance/cosine_distance.h"
#include "../include/vexdb/index/flat_index.h"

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

static double compute_recall(const vector<pair<VectorEntry, float>> &results,
                             const vector<int> &exact) {
    unordered_set<int> exact_set(exact.begin(), exact.end());
    int hits = 0;
    for (const auto &item : results) {
        if (exact_set.count(static_cast<int>(item.first.id))) {
            ++hits;
        }
    }
    return exact.empty() ? 1.0 : static_cast<double>(hits) / exact.size();
}

int main() {
    const int num_vectors = 100;
    const int dim = 16;
    const int num_queries = 20;

    mt19937 rng(12345);
    cosine_distance metric;
    flat_index flat;
    Index *idx = &flat;

    // 1. Generate and insert 100 vectors
    vector<VectorEntry> dataset;
    dataset.reserve(num_vectors);
    for (int i = 0; i < num_vectors; ++i) {
        VectorEntry entry;
        entry.id = i;
        entry.data = random_vector(dim, rng);
        entry.metadata = {{"label", "vec_" + to_string(i)}};
        dataset.push_back(entry);
        idx->insert(entry.id, entry);
    }

    assert(idx->size() == num_vectors);
    cout << "[PASS] Inserted " << idx->size() << " vectors.\n";

    // 2. Exact self-retrieval test
    for (int i = 0; i < 20; ++i) {
        int target_idx = i * 5;
        VectorEntry q = dataset[target_idx];
        auto res = idx->search(q, 1);
        assert(res.size() == 1);
        assert(res[0].first.id == dataset[target_idx].id);
        assert(res[0].second < 1e-4f);
    }
    cout << "[PASS] Self-retrieval top-1 exact match on 20/20 sampled vectors.\n";

    // 3. Exact top-K verification vs brute force on 20 random queries
    double total_recall_5 = 0.0;
    double total_recall_10 = 0.0;

    for (int q_idx = 0; q_idx < num_queries; ++q_idx) {
        VectorEntry query_entry;
        query_entry.id = -1;
        query_entry.data = random_vector(dim, rng);

        auto res5 = idx->search(query_entry, 5);
        vector<int> exact5 = brute_force_topk(dataset, query_entry.data, 5, metric);
        assert(res5.size() == 5);
        total_recall_5 += compute_recall(res5, exact5);

        auto res10 = idx->search(query_entry, 10);
        vector<int> exact10 = brute_force_topk(dataset, query_entry.data, 10, metric);
        assert(res10.size() == 10);
        total_recall_10 += compute_recall(res10, exact10);
    }

    double avg_recall_5 = total_recall_5 / num_queries;
    double avg_recall_10 = total_recall_10 / num_queries;
    cout << "Average Recall@5:  " << (avg_recall_5 * 100.0) << "%\n";
    cout << "Average Recall@10: " << (avg_recall_10 * 100.0) << "%\n";
    assert(avg_recall_5 == 1.0);
    assert(avg_recall_10 == 1.0);
    cout << "[PASS] Exact top-5 and top-10 match (100% recall).\n";

    // 4. Test save & load persistence to disk
    string bin_path = "/tmp/vexdb_flat_test.bin";
    flat.save(bin_path);
    ifstream check_file(bin_path, ios::binary | ios::ate);
    assert(check_file.is_open());
    auto file_bytes = check_file.tellg();
    assert(file_bytes > 0);
    check_file.close();
    cout << "[PASS] Saved flat_index to " << bin_path << " (" << file_bytes << " bytes).\n";

    flat_index loaded_flat;
    loaded_flat.load(bin_path);
    assert(loaded_flat.size() == num_vectors);

    for (int i = 0; i < 10; ++i) {
        int target_idx = i * 10;
        VectorEntry q = dataset[target_idx];
        auto res = loaded_flat.search(q, 1);
        assert(res.size() == 1);
        assert(res[0].first.id == dataset[target_idx].id);
        assert(res[0].first.metadata == dataset[target_idx].metadata);
        assert(res[0].second < 1e-4f);
    }
    cout << "[PASS] Loaded flat_index from disk and verified search + metadata round-trip.\n";

    // 5. Test update, delete_data, clear_data
    VectorEntry updated_entry = dataset[0];
    updated_entry.data = random_vector(dim, rng);
    updated_entry.metadata = {{"label", "updated_0"}};
    idx->update(0, updated_entry);
    assert(idx->size() == num_vectors);
    auto updated_res = idx->search(updated_entry, 1);
    assert(updated_res.size() == 1);
    assert(updated_res[0].first.id == 0);
    assert(updated_res[0].first.metadata == updated_entry.metadata);
    assert(updated_res[0].second < 1e-4f);

    idx->delete_data(0);
    assert(idx->size() == num_vectors - 1);
    auto after_delete = idx->search(updated_entry, 5);
    for (const auto &item : after_delete) {
        assert(item.first.id != 0);
    }

    idx->clear_data();
    assert(idx->size() == 0);
    assert(idx->search(updated_entry, 5).empty());
    cout << "[PASS] update, delete_data, and clear_data verified.\n";

    cout << "\nAll flat_index tests passed!\n";
    return 0;
}

