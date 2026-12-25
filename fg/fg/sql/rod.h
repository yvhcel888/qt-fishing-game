#pragma once
#include <string>
#include <vector>
#include "sql/sql.h"

using namespace std;

struct rod_info {
    int id;
    string name;
    int price;
    string icon;
    string description;
};

vector<rod_info> get_rods(MYSQL* conn);
int get_user_rod(MYSQL* conn, const string& user);
int set_user_rod(MYSQL* conn, const string& user, int rod_id);