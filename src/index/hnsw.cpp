#include "../../include/vexdb/index/hnsw_index.h"
using namespace std;

vector<int> HNSW_index::search_level(vector<float> &query,
                                     vector<int> candidates, int layer,
                                     int ef) {
  unordered_map<int, int> visited;
  vector<int> W = candidates;
  set<int> C(candidates.begin(), candidates.end());
  for (int c : candidates) {
    visited[c] = 1;
  }

  while (!C.empty()) {
    auto it = max_min_dist(query, W);
    auto it1 = max_min_dist(query, C);
    int c = it1[0].second;
    C.erase(c);

    if (it1[0].first > it[1].first) {
      break;
    }

    auto idx_it = id_to_index.find(c);
    if (idx_it == id_to_index.end() ||
        layer >= (int)nodes[idx_it->second].neighbours.size()) {
      continue;
    }

    for (auto e : nodes[idx_it->second].neighbours[layer]) {
      if (visited[e] == 0) {
        visited[e] = 1;
        auto furthest = max_min_dist(query, W);
        if (distance(e, query) < furthest[1].first || (int)W.size() < ef) {
          C.insert(e);
          W.push_back(e);

          if ((int)W.size() > ef) {
            auto it2 = max_min_dist(query, W);
            auto pos = find(W.begin(), W.end(), it2[1].second);
            if (pos != W.end()) {
              W.erase(pos);
            }
          }
        }
      }
    }
  }

  return W;
}
vector<int> HNSW_index::neighbours_simple(vector<float> &a, vector<int> C,
                                          int M) {
  priority_queue<pair<float, int>> pq;
  for (int i = 0; i < C.size(); i++) {
    float dist = distance(a, C[i]);
    pq.push({dist, C[i]});
    if (pq.size() > M) {
      pq.pop();
    }
  }

  vector<int> ans(0);
  while (!pq.empty()) {
    ans.push_back(pq.top().second);
    pq.pop();
  }

  return ans;
}
vector<int> HNSW_index::neighbours_heuristic(vector<float> &a, vector<int> C,
                                             int M, int layer,
                                             bool extendCandidates,
                                             bool keepPrunedConnections) {
  vector<int> R;
  set<int> in_W(C.begin(), C.end());

  if (extendCandidates) {
    for (int e : C) {
      auto it = id_to_index.find(e);
      if (it == id_to_index.end() ||
          layer >= (int)nodes[it->second].neighbours.size()) {
        continue;
      }
      for (int eadj : nodes[it->second].neighbours[layer]) {
        in_W.insert(eadj);
      }
    }
  }

  // Min-heap ordered by distance to query vector `a`
  priority_queue<pair<float, int>, vector<pair<float, int>>,
                 greater<pair<float, int>>>
      W;
  for (int e : in_W) {
    W.push({distance(a, e), e});
  }

  priority_queue<pair<float, int>, vector<pair<float, int>>,
                 greater<pair<float, int>>>
      Wd;

  while (!W.empty() && (int)R.size() < M) {
    pair<float, int> top = W.top();
    W.pop();

    float dist_e_q = top.first;
    int e = top.second;

    bool closer_to_q = true;
    for (int r : R) {
      if (distance(e, r) <= dist_e_q) {
        closer_to_q = false;
        break;
      }
    }

    if (closer_to_q) {
      R.push_back(e);
    } else {
      Wd.push({dist_e_q, e});
    }
  }

  if (keepPrunedConnections) {
    while (!Wd.empty() && (int)R.size() < M) {
      R.push_back(Wd.top().second);
      Wd.pop();
    }
  }

  return R;
}

void HNSW_index::update_graph(VectorEntry &q, int efConstruction) {
  int l = random_level();

  ll new_idx = static_cast<ll>(table_data.size());
  table_data.push_back(q);
  id_to_index[q.id] = new_idx;

  Node newnode;
  newnode.id = static_cast<int>(q.id);
  newnode.neighbours.resize(l + 1);
  nodes.push_back(newnode);

  //if there is no data in the hnsw
  if (new_idx == 0) {
    entry_point_ = static_cast<int>(q.id);
    max_level = l;
    return;
  }

  vector<int> W;
  int ep = entry_point_;
  int L = max_level;

  for (int i = L; i > l; i--) {
    W = search_level(q.data, {ep}, i, 1);
    ep = max_min_dist(q.data, W)[0].second;
  }


  for (int i = min(L, l); i >= 0; i--) {
    W = search_level(q.data, {ep}, i, efConstruction);
    int m_max = (i == 0) ? 2 * M_ : M_;
    vector<int> selected = neighbours_heuristic(q.data, W, M_, i);
    nodes[new_idx].neighbours[i] = selected;

    for (int nextdoor : selected) {
      ll idx = id_to_index[nextdoor];
      nodes[idx].neighbours[i].push_back(static_cast<int>(q.id));
      if (static_cast<int>(nodes[idx].neighbours[i].size()) > m_max) {
        nodes[idx].neighbours[i] = neighbours_heuristic(
            table_data[idx].data, nodes[idx].neighbours[i], m_max, i);
      }
    }

    if (!W.empty()) {
      ep = max_min_dist(q.data, W)[0].second;
    }
  }

  if (l > L) {
    entry_point_ = static_cast<int>(q.id);
    max_level = l;
  }
}

float HNSW_index::distance(vector<float> &a, int id) {
  ll idx = id_to_index[id];
  return dist->compute(a, table_data[idx].data);
}
float HNSW_index::distance(int id, vector<float> &a) {
  ll idx = id_to_index[id];
  return dist->compute(a, table_data[idx].data);
}
float HNSW_index::distance(vector<float> &a, vector<float> &b) {
  return dist->compute(a, b);
}
float HNSW_index::distance(int idx1, int idx2) {
  return dist->compute(table_data[id_to_index[idx1]].data,
                            table_data[id_to_index[idx2]].data);
}

vector<int> HNSW_index::search(vector<float> &query, int limit) {
  if (nodes.empty() || limit <= 0) {
    return {};
  }

  vector<int> W;
  int ep = entry_point_;
  int L = max_level;
  for (int i = L; i >= 1; i--) {
    W = search_level(query, {ep}, i, 1);
    ep = max_min_dist(query, W)[0].second;
  }

  W = search_level(query, {ep}, 0, max(limit, efSearch_));

  vector<int> ans;
  priority_queue<pair<float, int>> pq;
  for (int i = 0; i < (int)W.size(); i++) {
    float d = distance(query, W[i]);
    pq.push({d, W[i]});
    if ((int)pq.size() > limit) {
      pq.pop();
    }
  }

  while (!pq.empty()) {
    ans.push_back(pq.top().second);
    pq.pop();
  }
  reverse(ans.begin(), ans.end());

  return ans;
}

void HNSW_index::insert(VectorEntry &a) { update_graph(a, efConstruction_); }

void HNSW_index::insert(ll id, VectorEntry &a) {
  VectorEntry entry = a;
  entry.id = id;
  update_graph(entry, efConstruction_);
}

vector<pair<VectorEntry, float>> HNSW_index::search(VectorEntry &a,
                                                    int limit) {
  vector<int> ids = search(a.data, limit);
  vector<pair<VectorEntry, float>> result;
  result.reserve(ids.size());
  for (int id : ids) {
    ll idx = id_to_index[id];
    result.push_back({table_data[idx], distance(a.data, id)});
  }
  return result;
}

void HNSW_index::update(ll id, VectorEntry &a) {
  auto it = id_to_index.find(id);
  if (it == id_to_index.end()) {
    return;
  }
  delete_data(id);
  insert(id, a);
}

void HNSW_index::delete_data(ll id) {
  auto it = id_to_index.find(id);
  if (it == id_to_index.end()) {
    return;
  }

  ll idx = it->second;
  int int_id = static_cast<int>(id);

  // Remove edges pointing to deleted node from all neighbors
  for (Node &node : nodes) {
    for (auto &layer_nbrs : node.neighbours) {
      layer_nbrs.erase(remove(layer_nbrs.begin(), layer_nbrs.end(), int_id),
                       layer_nbrs.end());
    }
  }

  ll last_idx = static_cast<ll>(table_data.size()) - 1;
  if (idx != last_idx) {
    table_data[idx] = table_data[last_idx];
    nodes[idx] = nodes[last_idx];
    id_to_index[table_data[idx].id] = idx;
  }
  table_data.pop_back();
  nodes.pop_back();
  id_to_index.erase(id);

  if (nodes.empty()) {
    entry_point_ = -1;
    max_level = -1;
  } else if (entry_point_ == int_id) {
    int best_ep = nodes[0].id;
    int best_lvl = static_cast<int>(nodes[0].neighbours.size()) - 1;
    for (const Node &n : nodes) {
      int lvl = static_cast<int>(n.neighbours.size()) - 1;
      if (lvl > best_lvl) {
        best_lvl = lvl;
        best_ep = n.id;
      }
    }
    entry_point_ = best_ep;
    max_level = best_lvl;
  }
}

void HNSW_index::clear_data() {
  table_data.clear();
  nodes.clear();
  id_to_index.clear();
  entry_point_ = -1;
  max_level = -1;
}

int HNSW_index::size() { return static_cast<int>(table_data.size()); }