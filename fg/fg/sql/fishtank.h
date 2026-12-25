#pragma once
#include <string>
#include <vector>
#include "sql/sql.h"

using namespace std;

struct user_fish_info {
    int id;
    int fish_def_id;
    int in_tank;
    string name;
    int base_price;
    string image;
    string description;
};

vector<user_fish_info> get_user_fish(MYSQL* conn, const string& user);
int set_fish_in_tank(MYSQL* conn, const string& user, int fish_id, int in_tank);
int sell_fish(MYSQL* conn, const string& user, int fish_id);
