#pragma once
#include <iostream>
#include <bits/stdc++.h>
#include <string>
#include "types.h"
#include "index/index.h"
using namespace std;
using ll = long long;

namespace vexdb {

class Collection{
        string name_;
        Index* index;
    public:
        Collection(string name, Index* ind){
            name_ = name;
            index = ind;
        };

        void insert(ll id,VectorEntry&a){
            a.id = id;
            index->insert(id, a);
        };
        vector<pair<VectorEntry, float>> search(VectorEntry&a, int limit){
            return index->search(a, limit);
        };
        void update(ll id, VectorEntry&a){
            a.id = id;
            index->update(id, a);
        };
        void remove(ll id){
            index->delete_data(id);
        };
        void save(string &path){
            index->save(path);
        };

        void load(string &path)
        {
            index->load(path);
        }

        void clear_data()
        {
            index->clear_data();
        }

        ll size()
        {
           return index->size();
        };
        const string &name() const
        {
            return name_;
        }
};

} // namespace vexdb