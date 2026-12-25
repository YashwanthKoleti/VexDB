#include <cassert>
#include <chrono>
#include <cmath>
#include <iostream>
#include <random>
#include <vector>

#include "../include/vexdb/distance/cosine_distance.h"
#include "../include/vexdb/distance/dot_prod.h"
#include "../include/vexdb/distance/l2_distance.h"

using namespace std;

static vector<float> random_vector(int dim, mt19937 &rng) {
    uniform_real_distribution<float> dist(-1.0f, 1.0f);
    vector<float> v(dim);
    for (int i = 0; i < dim; ++i) {
        v[i] = dist(rng);
    }
    return v;
}

template <typename Metric>
bool test_metric(const string &name, Metric &metric, mt19937 &rng) {
    int dims[] = {1, 3, 4, 8, 16, 64, 256, 1024};
    for (int dim : dims) {
        for (int trial = 0; trial < 5; ++trial) {
            vector<float> a = random_vector(dim, rng);
            vector<float> b = random_vector(dim, rng);

            float expected = metric.compute(a, b);
            float actual = metric.compute_fast(a, b);
            if (fabs(expected - actual) > 1e-3f) {
                cerr << "[FAIL] " << name << "::compute_fast mismatch at dim=" << dim
                     << ": compute=" << expected
                     << ", compute_fast=" << actual << "\n";
                return false;
            }
        }
    }
    cout << "[PASS] " << name << "::compute_fast matches compute across all dims.\n";
    return true;
}

int main() {
    mt19937 rng(42);
    l2_distance l2;
    dot_prod dp;
    cosine_distance cos_d;
    bool all_passed = true;

    // 1. Deterministic edge cases
    vector<float> v1 = {1.0f, 2.0f, 3.0f, 4.0f};
    vector<float> v2 = {1.0f, 2.0f, 3.0f, 4.0f};
    vector<float> zero = {0.0f, 0.0f, 0.0f, 0.0f};
    vector<float> ortho_a = {1.0f, 0.0f, 0.0f, 0.0f};
    vector<float> ortho_b = {0.0f, 1.0f, 0.0f, 0.0f};

    assert(fabs(l2.compute_fast(v1, v2)) < 1e-5f);
    assert(fabs(dp.compute_fast(ortho_a, ortho_b) - 1.0f) < 1e-5f);
    assert(fabs(cos_d.compute_fast(v1, zero) - 1.0f) < 1e-5f);
    if (fabs(cos_d.compute_fast(ortho_a, ortho_b) - 1.0f) >= 1e-5f) {
        cerr << "[FAIL] cosine_distance::compute_fast orthogonal check: expected 1.0, got "
             << cos_d.compute_fast(ortho_a, ortho_b) << "\n";
        all_passed = false;
    }
    if (fabs(cos_d.compute_fast(v1, v2)) >= 1e-5f) {
        cerr << "[FAIL] cosine_distance::compute_fast identical check: expected 0.0, got "
             << cos_d.compute_fast(v1, v2) << "\n";
        all_passed = false;
    }

    // 2. Randomized compute vs compute_fast checks
    all_passed &= test_metric("l2_distance", l2, rng);
    all_passed &= test_metric("dot_prod", dp, rng);
    all_passed &= test_metric("cosine_distance", cos_d, rng);

    // 3. Timing comparison on a large vector (dim = 1,000,000)
    const int big_dim = 1000000;
    vector<float> big_a = random_vector(big_dim, rng);
    vector<float> big_b = random_vector(big_dim, rng);

    auto t0 = chrono::high_resolution_clock::now();
    volatile float res_seq = l2.compute(big_a, big_b);
    auto t1 = chrono::high_resolution_clock::now();
    volatile float res_fast = l2.compute_fast(big_a, big_b);
    auto t2 = chrono::high_resolution_clock::now();
    (void)res_seq;
    (void)res_fast;

    auto seq_us = chrono::duration_cast<chrono::microseconds>(t1 - t0).count();
    auto fast_us = chrono::duration_cast<chrono::microseconds>(t2 - t1).count();
    cout << "[INFO] L2 (dim=" << big_dim << "): compute=" << seq_us
         << " us, compute_fast=" << fast_us << " us\n";

    if (!all_passed) {
        cerr << "\nSome compute_fast tests failed!\n";
        return 1;
    }

    cout << "\nAll distance compute_fast tests passed!\n";
    return 0;
}
