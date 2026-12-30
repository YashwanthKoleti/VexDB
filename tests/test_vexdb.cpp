#include <cassert>
#include <cmath>
#include <iostream>
#include <random>
#include <string>
#include <vector>

#include "../include/vexdb/index/flat_index.h"
#include "../include/vexdb/index/hnsw_index.h"
#include "../include/vexdb/vexdb.h"

using namespace std;

static vector<float> random_vector(int dim, mt19937 &rng) {
    uniform_real_distribution<float> dist(-1.0f, 1.0f);
    vector<float> v(dim);
    for (int i = 0; i < dim; ++i) {
        v[i] = dist(rng);
    }
    return v;
}

int main() {
    const string db_dir = "/tmp/vexdb_integration_test";
    const int dim = 32;
    mt19937 rng(42);

    HNSW_index hnsw(DistanceMetric::cosine, /*M=*/16, /*efConstruction=*/100, /*efSearch=*/50, /*seed=*/42);
    flat_index flat;

    vexdb::VexDb db(db_dir);
    vexdb::Collection &articles = db.create_collection("articles", &hnsw);
    vexdb::Collection &users = db.create_collection("users", &flat);

    assert(db.has_collection("articles"));
    assert(db.has_collection("users"));

    // 1. Insert 100 vectors into HNSW collection and 50 into flat collection
    vector<VectorEntry> article_data(100);
    for (int i = 0; i < 100; ++i) {
        article_data[i].data = random_vector(dim, rng);
        article_data[i].metadata = {{"type", "article"}, {"idx", to_string(i)}};
        articles.insert(i, article_data[i]);
    }

    vector<VectorEntry> user_data(50);
    for (int i = 0; i < 50; ++i) {
        user_data[i].data = random_vector(dim, rng);
        user_data[i].metadata = {{"type", "user"}, {"idx", to_string(i)}};
        users.insert(1000 + i, user_data[i]);
    }

    assert(articles.size() == 100);
    assert(users.size() == 50);
    cout << "[PASS] Inserted 100 vectors into 'articles' (HNSW) and 50 into 'users' (flat).\n";

    // 2. Search both collections
    for (int i = 0; i < 10; ++i) {
        int a_idx = i * 10;
        auto a_res = articles.search(article_data[a_idx], 3);
        assert(a_res.size() == 3);
        assert(a_res[0].first.id == a_idx);
        assert(a_res[0].second < 1e-4f);

        int u_idx = i * 5;
        auto u_res = users.search(user_data[u_idx], 1);
        assert(u_res.size() == 1);
        assert(u_res[0].first.id == 1000 + u_idx);
        assert(u_res[0].second < 1e-4f);
    }
    cout << "[PASS] Search verified on both HNSW and flat collections.\n";

    // 3. Save entire database to disk and reload into a fresh VexDb
    db.save();

    HNSW_index hnsw_reloaded;
    flat_index flat_reloaded;
    vexdb::VexDb db_reloaded(db_dir);
    db_reloaded.create_collection("articles", &hnsw_reloaded);
    db_reloaded.create_collection("users", &flat_reloaded);
    db_reloaded.load();

    vexdb::Collection &articles_r = db_reloaded.get_collection("articles");
    vexdb::Collection &users_r = db_reloaded.get_collection("users");
    assert(articles_r.size() == 100);
    assert(users_r.size() == 50);

    auto a_reload_res = articles_r.search(article_data[42], 1);
    assert(a_reload_res.size() == 1);
    assert(a_reload_res[0].first.id == 42);
    assert(a_reload_res[0].first.metadata == article_data[42].metadata);

    auto u_reload_res = users_r.search(user_data[17], 1);
    assert(u_reload_res.size() == 1);
    assert(u_reload_res[0].first.id == 1017);
    assert(u_reload_res[0].first.metadata == user_data[17].metadata);
    cout << "[PASS] VexDb save/load round-trip verified for both collections.\n";

    // 4. Update, remove, drop_collection, flush
    VectorEntry updated = article_data[0];
    updated.data = random_vector(dim, rng);
    updated.metadata = {{"type", "updated"}};
    articles_r.update(0, updated);
    auto upd_res = articles_r.search(updated, 1);
    assert(upd_res.size() == 1 && upd_res[0].first.id == 0);
    assert(upd_res[0].first.metadata == updated.metadata);

    articles_r.remove(0);
    assert(articles_r.size() == 99);

    db_reloaded.drop_collection("users");
    assert(!db_reloaded.has_collection("users"));

    db_reloaded.flush();
    assert(!db_reloaded.has_collection("articles"));
    cout << "[PASS] update, remove, drop_collection, and flush verified.\n";

    cout << "\nAll VexDb & Collection tests passed!\n";
    return 0;
}
