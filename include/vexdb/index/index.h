#pragma once
#include <iostream>
#include <bits/stdc++.h>
#include "../types.h"
using namespace std;
using ll = long long;

class Index{
    public:
        virtual ~Index() = default;
        virtual void insert(ll id,VectorEntry&a) = 0;
        virtual vector<pair<VectorEntry, float>> search(VectorEntry&a, int limit) = 0;
        virtual void update(ll id, VectorEntry&a) = 0;
        virtual void delete_data(ll id) = 0;
        virtual void clear_data() = 0;
        virtual int size() = 0;
        virtual void save(string &filename) = 0;
        virtual void load(string &filename) = 0;
};