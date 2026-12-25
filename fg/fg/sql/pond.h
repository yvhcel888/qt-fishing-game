#pragma once
#include<iostream>
#include<vector>
using namespace std;
struct pond_info {
    int id;
    string name;
    string description;
    string bg_image;
};
vector<pond_info> get_pond(MYSQL* conn);
