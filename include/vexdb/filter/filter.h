#pragma once
#include <iostream>
#include <bits/stdc++.h>
#include "../types.h"
#include "../index/index.h"

using namespace std;
using ll = long long;

class Filter{
    public:
        vector<pair<string,string>> constraints;
        virtual vector<VectorEntry> filter(vector<VectorEntry>&a) = 0;
};