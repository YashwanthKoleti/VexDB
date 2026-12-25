#pragma once
#include <iostream>
#include <bits/stdc++.h>
//other cpu architecture smid instructions set can be added as needed in future

#ifdef __APPLE__
#include <Accelerate/Accelerate.h>
#endif
using namespace std;

/*check about static method instead of uisng virtual in distance.h*/
/* check about arxv2*/

class Distance{
    public:
        virtual ~Distance() = default;
        virtual float compute_single_thread(vector<float>&a, vector<float>&b)=0;
        //gona use arxv2 for this
        // cant use avx2 on mac, need to use arm
        // there is no use of using openmp for doing dot product as doing it adds 
        // more work like thread synchronization and stuff, where as smid are way faster
        virtual float compute(vector<float>&a, vector<float>&b)=0;
};