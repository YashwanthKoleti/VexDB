#pragma once
#include <iostream>
#include <bits/stdc++.h>
#include <arm_neon.h>
using namespace std;

/*check about static method instead of uisng virtual in distance.h*/
/* check about arxv2*/

class Distance{
    public:
        virtual ~Distance() = default;
        virtual float compute(vector<float>&a, vector<float>&b)=0;
        //gona use arxv2 for this
        // cant use avx2 on mac, need to use arm
        float compute_fast(vector<float>&a, vector<float>&b);
};