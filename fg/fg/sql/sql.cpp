#include"sql.h"
#include<iostream>
#include<mysql.h>
#include<QString>
#include<QDebug>
#include<vector>
#include<string>
#include"md5/md5.h"
#include"rod.h"
#include"ui/ui.h"
#include"pond.h"
#include"fish.h"
using namespace std;

string escape_str(MYSQL* conn, const std::string& s)
{
    string out(s.size() * 2 + 1, '\0');
    unsigned long len = mysql_real_escape_string(
        conn, &out[0], s.c_str(), (unsigned long)s.size());
    out.resize(len);
    return out;
}
MYSQL* connect()
{
    MYSQL* conn = mysql_init(nullptr);
    if (!conn) return nullptr;
    enum mysql_ssl_mode disable_ssl = SSL_MODE_DISABLED;
    mysql_options(conn, MYSQL_OPT_SSL_MODE, &disable_ssl);

    if (!mysql_real_connect(
        conn,
        "127.0.0.1",
        "root",
        "123456",
        "fishing_game",
        3306,
        nullptr,
        CLIENT_FOUND_ROWS))
    {
        cout << "connect error:" << mysql_error(conn);
        mysql_close(conn);
        return nullptr;
    }

    mysql_set_character_set(conn, "utf8mb4");
    cout << "connect success!\n";
    return conn;
}
/*
账号密码区域，ui.cpp里面会调用
*/
bool insert_account(MYSQL* conn, const string& user, const string& pwd)
{
    string sql = "INSERT INTO user(username, password) VALUES('" + escape_str(conn, user) + "','" + escape_str(conn, pwd) + "')";

    if (mysql_query(conn, sql.c_str()) != 0) {
        qDebug() << "insert_account error:" << mysql_error(conn);
        return false;
    }
    return true;
}

int select_account(MYSQL* conn, const string& user, const string& pwd)
{
    string escaped_user = escape_str(conn, user);
    string sql1 = "SELECT * FROM user WHERE username = '" + escaped_user + "'";
    if (mysql_query(conn, sql1.c_str()) != 0)
    {
        qDebug() << "select_account error:" << mysql_error(conn);
        return -1;
    }

    MYSQL_RES* res1 = mysql_store_result(conn);
    if (res1 == nullptr)
    {
        return -1;
    }

    MYSQL_ROW row1 = mysql_fetch_row(res1);
    mysql_free_result(res1);
    if (row1 == nullptr)
    {
        return 0; // 没查到
    }

    string pwd_md5 = md5(pwd);
    string escaped_pwd = escape_str(conn, pwd_md5);
    string sql2 = "SELECT username FROM user WHERE username = '" + escaped_user + "' AND password = '" + escaped_pwd + "'";
    if (mysql_query(conn, sql2.c_str()) != 0)
    {
        qDebug() << "select_account error:" << mysql_error(conn);
        return -1;
    }

    MYSQL_RES* res2 = mysql_store_result(conn);
    if (res2 == nullptr)
    {
        return -1;
    }

    MYSQL_ROW row2 = mysql_fetch_row(res2);
    mysql_free_result(res2);
    if (row2 == nullptr)
    {
        return 1; // 密码错误
    }

    return 2; // 正确
}

int update_password(MYSQL* conn, const string& user,const string& old_pwd, const string& new_pwd)
{
    string esc_user = escape_str(conn, user);
    string old_md5 = md5(old_pwd);
    string new_md5 = md5(new_pwd);

    string esc_old = escape_str(conn, old_md5);
    string esc_new = escape_str(conn, new_md5);

    string sql = "UPDATE user SET password = '" + esc_new + "' WHERE username = '" + esc_user + "' AND password = '" + esc_old + "'";

    if (mysql_query(conn, sql.c_str()) != 0)
    {
        qDebug() << "update_password error:" << mysql_error(conn);
        return -1;
    }

    my_ulonglong affected = mysql_affected_rows(conn);
    return (affected > 0) ? 1 : 0;
}
//查游戏名
string select_nickname(MYSQL* conn, const string& user)
{
    if (!conn) {
        qDebug() << "select_nickname error: mysql connection is null";
        return "";
    }

    string esc_user = escape_str(conn, user);
    string sql = "SELECT nickname FROM user WHERE username = '" + esc_user + "'";

    if (mysql_query(conn, sql.c_str()) != 0) {
        qDebug() << "select_nickname error:" << mysql_error(conn);
        return "";
    }

    MYSQL_RES* res = mysql_store_result(conn);
    if (!res) {
        qDebug() << "select_nickname error:" << mysql_error(conn);
        return "";
    }

    string nickname;
    MYSQL_ROW row = mysql_fetch_row(res);
    if (row && row[0] != nullptr) {
        nickname = row[0];
    }

    mysql_free_result(res);
    return nickname;
}
//检查nickname是否重复
int check_nickname(MYSQL* conn, const string &nickname)
{
    if (!conn) {
        qDebug() << "check_nickname error: mysql connection is null";
        return -1;
    }
    string escnickname = escape_str(conn, nickname);
    string sql = "SELECT nickname FROM user WHERE nickname = '" + escnickname + "'";
    if (mysql_query(conn, sql.c_str()) != 0) {
        qDebug() << "check_nickname error:" << mysql_error(conn);
        return -1;
    }
    MYSQL_RES* res = mysql_store_result(conn);
    if (!res) {
        qDebug() << "select_nickname error:" << mysql_error(conn);
        return -1;
    }
    MYSQL_ROW row = mysql_fetch_row(res);
    if (row == nullptr)
    {
        mysql_free_result(res);
        return 0;//空
    }
    mysql_free_result(res);
    return 1;//非空
}
//加入nickname
int add_nickname(MYSQL* conn, const string& nickname, const string& user)
{
    if (!conn) {
        qDebug() << "add_nickname error: mysql connection is null";
        return -1;
    }
    string escnickname = escape_str(conn, nickname);
    string escuser = escape_str(conn, user);
    string sql = "UPDATE user SET nickname = '" + escnickname + "' WHERE username = '" + escuser + "'";
    if (mysql_query(conn, sql.c_str()) != 0) {
        qDebug() << "add_nickname error:" << mysql_error(conn);
        return -1;
    }
    return 0;
}
//查金币
int seclct_coin(MYSQL* conn,const string& user)
{
    if (!conn) {
        qDebug() << "seclct_coin error: mysql connection is null";
        return -1;
    }
    string escuser = escape_str(conn, user);
    string sql = "SELECT coins from user WHERE username='" + escuser + "'";
    if (mysql_query(conn, sql.c_str()) != 0) {
        qDebug() << "seclct_coin error:" << mysql_error(conn);
        return -1;
    }
    MYSQL_RES* res = mysql_store_result(conn);
    if (!res) {
        qDebug() << "seclct_coin error:" << mysql_error(conn);
        return -1;
    }
    MYSQL_ROW row = mysql_fetch_row(res);
    int coins = atoi(row[0]);
    mysql_free_result(res);
    return coins;
}
//修改金币
int update_coin(MYSQL* conn, const string& user, int num, string action)
{
    if (!conn) {
        qDebug() << "updatecoin error: mysql connection is null";
        return -1;
    }

    string escuser = escape_str(conn, user);
    string sql;

    if (action == "add") {
        sql = "UPDATE user SET coins = coins + " + to_string(num) + " WHERE username='" + escuser + "'";
    }
    else if (action == "sub") {
        sql = "UPDATE user SET coins = coins - " + to_string(num) + " WHERE username='" + escuser + "'";
    }
    if (mysql_query(conn, sql.c_str()) != 0) {
        qDebug() << "updatecoin error:" << mysql_error(conn);
        return -1;
    }
    return 0;
}
//查鱼竿
vector<rod_info> get_rods(MYSQL* conn)
{
    vector<rod_info> list;
    if (!conn) {
        qDebug() << "get_rods error: mysql connection is null";
        return list;
    }

    string sql = "SELECT id, name, price, icon, description FROM rod ORDER BY id";
    if (mysql_query(conn, sql.c_str()) != 0) {
        qDebug() << "get_rods error:" << mysql_error(conn);
        return list;
    }

    MYSQL_RES* res = mysql_store_result(conn);
    if (!res) {
        qDebug() << "get_rods error:" << mysql_error(conn);
        return list;
    }

    MYSQL_ROW row;
    while ((row = mysql_fetch_row(res)))
    {
        rod_info r;
        r.id = atoi(row[0]);
        r.name = row[1] ? row[1] : "";
        r.price = atoi(row[2]);
        r.icon = row[3] ? row[3] : "";
        r.description = row[4] ? row[4] : "";
        list.push_back(r);
    }

    mysql_free_result(res);
    return list;
}
//查装备的鱼竿
int get_user_rod(MYSQL* conn, const string& user)
{
    if (!conn) {
        qDebug() << "get_user_rod error: mysql connection is null";
        return -1;
    }

    string escuser = escape_str(conn, user);
    string sql = "SELECT rod_id FROM user WHERE username='" + escuser + "'";

    if (mysql_query(conn, sql.c_str()) != 0) {
        qDebug() << "get_user_rod error:" << mysql_error(conn);
        return -1;
    }

    MYSQL_RES* res = mysql_store_result(conn);
    if (!res) {
        qDebug() << "get_user_rod error:" << mysql_error(conn);
        return -1;
    }

    int rod_id = -1;
    MYSQL_ROW row = mysql_fetch_row(res);
    if (row && row[0] != nullptr)
    {
        rod_id = atoi(row[0]);
    }

    mysql_free_result(res);
    return rod_id;
}
//买鱼竿
int set_user_rod(MYSQL* conn, const string& user, int rod_id)
{
    if (!conn) {
        qDebug() << "set_user_rod error: mysql connection is null";
        return -1;
    }

    string escuser = escape_str(conn, user);
    string sql = "UPDATE user SET rod_id=" + to_string(rod_id) +
        " WHERE username='" + escuser + "'";

    if (mysql_query(conn, sql.c_str()) != 0) {
        qDebug() << "set_user_rod error:" << mysql_error(conn);
        return -1;
    }

    return 0;
}
//查地图
vector<pond_info> get_pond(MYSQL* conn)
{
    vector<pond_info> list;
    if (!conn) {
        qDebug() << "get_pond error: mysql connection is null";
        return list;
    }

    string sql = "SELECT id, name, description ,bg_image FROM pond ORDER BY id";
    if (mysql_query(conn, sql.c_str()) != 0) {
        qDebug() << "get_pond error:" << mysql_error(conn);
        return list;
    }

    MYSQL_RES* res = mysql_store_result(conn);
    if (!res) {
        qDebug() << "get_pond error:" << mysql_error(conn);
        return list;
    }

    MYSQL_ROW row;
    while ((row = mysql_fetch_row(res)))
    {
        pond_info r;
        r.id = atoi(row[0]);
        r.name = row[1];
        r.description = row[2];
        r.bg_image = row[3];
        list.push_back(r);
    }
    mysql_free_result(res);
    return list;
}

// 查玩家是否拥有某根鱼竿：1 拥有，0 没有，-1 错误
int check_user_rod(MYSQL* conn, const string& user, int rod_id)
{
    if (!conn) {
        qDebug() << "check_user_rod error: mysql connection is null";
        return -1;
    }

    string escuser = escape_str(conn, user);
    string sql = "SELECT ur.id FROM user_rod ur "
        "JOIN user u ON ur.user_id = u.id "
        "WHERE u.username='" + escuser + "' AND ur.rod_id=" + to_string(rod_id);

    if (mysql_query(conn, sql.c_str()) != 0) {
        qDebug() << "check_user_rod error:" << mysql_error(conn);
        return -1;
    }

    MYSQL_RES* res = mysql_store_result(conn);
    if (!res) {
        qDebug() << "check_user_rod error:" << mysql_error(conn);
        return -1;
    }

    MYSQL_ROW row = mysql_fetch_row(res);
    mysql_free_result(res);

    return row ? 1 : 0;
}

// 给玩家添加拥有的鱼竿
int add_user_rod(MYSQL* conn, const string& user, int rod_id)
{
    if (!conn) {
        qDebug() << "add_user_rod error: mysql connection is null";
        return -1;
    }

    string escuser = escape_str(conn, user);
    string sql = "INSERT INTO user_rod(user_id, rod_id) "
        "SELECT id, " + to_string(rod_id) +
        " FROM user WHERE username='" + escuser + "'";

    if (mysql_query(conn, sql.c_str()) != 0) {
        qDebug() << "add_user_rod error:" << mysql_error(conn);
        return -1;
    }
    return 0;
}

vector<fish_def_info> get_pond_fish(MYSQL* conn, int pond_id)
{
    vector<fish_def_info> list;
    if (!conn) {
        qDebug() << "get_pond_fish error: mysql connection is null";
        return list;
    }

    string sql = "SELECT id, name, base_price, image, description FROM fish_def WHERE pond_id=" + to_string(pond_id) + " ORDER BY id";
    if (mysql_query(conn, sql.c_str()) != 0) {
        qDebug() << "get_pond_fish error:" << mysql_error(conn);
        return list;
    }

    MYSQL_RES* res = mysql_store_result(conn);
    if (!res) {
        qDebug() << "get_pond_fish error:" << mysql_error(conn);
        return list;
    }

    MYSQL_ROW row;
    while ((row = mysql_fetch_row(res)))
    {
        fish_def_info f;
        f.id = atoi(row[0]);
        f.name = row[1] ? row[1] : "";
        f.base_price = atoi(row[2]);
        f.image = row[3] ? row[3] : "";
        f.description = row[4] ? row[4] : "";
        list.push_back(f);
    }

    mysql_free_result(res);
    return list;
}

int add_fish(MYSQL* conn, const string& user, int fish_def_id)
{
    if (!conn) {
        qDebug() << "add_fish error: mysql connection is null";
        return -1;
    }

    string escuser = escape_str(conn, user);
    string sql = "INSERT INTO fish(user_id, fish_def_id, in_tank) "
        "SELECT id, " + to_string(fish_def_id) + ", 0 "
        "FROM user WHERE username='" + escuser + "'";

    if (mysql_query(conn, sql.c_str()) != 0) {
        qDebug() << "add_fish error:" << mysql_error(conn);
        return -1;
    }
    return 0;
}