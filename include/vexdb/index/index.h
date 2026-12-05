#include <iostream>
#include <bits/stdc++.h>
using namespace std;
using ll = long long;

class Index{
    public:
        virtual void insert(ll id,vector<float>&a) = 0;
        virtual vector<pair<ll,vector<float>>> search(vector<float>&a) = 0;
};