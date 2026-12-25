#pragma once
#include <iostream>
#include <bits/stdc++.h>
using namespace std;
using ll = long long;

class VectorEntry{
    public:
        ll id;
        vector<float> data;
        vector<pair<string,string>> metadata;
};

enum DistanceMetric{
        cosine,
        l2,
        dot_product
};