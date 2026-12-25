#pragma once
#include <string>
#include <vector>
#include "sql/sql.h"

using namespace std;

struct fish_def_info {
    int id;
    string name;
    int base_price;
    string image;
    string description;
};

vector<fish_def_info> get_pond_fish(MYSQL* conn, int pond_id);
int add_fish(MYSQL* conn, const string& user, int fish_def_id);