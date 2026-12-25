#pragma once
#include<iostream>
#include<mysql.h>
using namespace std;
MYSQL* connect();
int select_account(MYSQL* conn, const string& user, const string& pwd);
bool insert_account(MYSQL* conn, const string& user, const string& pwd);
int update_password(MYSQL* conn, const string& user, const string& old_pwd, const string& new_pwd);
string select_nickname(MYSQL* conn, const std::string& user);
string escape_str(MYSQL* conn, const std::string& s);
int check_nickname(MYSQL* conn, const string& nickname);
int add_nickname(MYSQL* conn, const string& nickname, const string& user);
int seclct_coin(MYSQL* conn, const string& user);
int update_coin(MYSQL* conn, const string& user, int num, string action);
int check_user_rod(MYSQL* conn, const string& user, int rod_id);
int add_user_rod(MYSQL* conn, const string& user, int rod_id);