#pragma once
#include <iostream>
#include <bits/stdc++.h>
using namespace std;

/*check about static method instead of uisng virtual in distance.h*/

class distance{
    public:
        virtual float compute(vector<float>&a, vector<float>&b)=0;
};