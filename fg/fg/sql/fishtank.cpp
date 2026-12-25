#include "fishtank.h"
#include <mysql.h>
#include <QDebug>

//查玩家的全部鱼（含鱼种名、售价、图片、描述），缸中鱼排前面
vector<user_fish_info> get_user_fish(MYSQL* conn, const string& user)
{
    vector<user_fish_info> list;
    if (!conn) {
        qDebug() << "get_user_fish error: mysql connection is null";
        return list;
    }

    string escuser = escape_str(conn, user);
    string sql = "SELECT f.id, f.fish_def_id, f.in_tank, d.name, d.base_price, d.image, d.description "
        "FROM fish f JOIN fish_def d ON d.id = f.fish_def_id "
        "JOIN user u ON u.id = f.user_id "
        "WHERE u.username='" + escuser + "' ORDER BY f.in_tank DESC, f.id";

    if (mysql_query(conn, sql.c_str()) != 0) {
        qDebug() << "get_user_fish error:" << mysql_error(conn);
        return list;
    }

    MYSQL_RES* res = mysql_store_result(conn);
    if (!res) {
        qDebug() << "get_user_fish error:" << mysql_error(conn);
        return list;
    }

    MYSQL_ROW row;
    while ((row = mysql_fetch_row(res)))
    {
        user_fish_info f;
        f.id = atoi(row[0]);
        f.fish_def_id = atoi(row[1]);
        f.in_tank = atoi(row[2]);
        f.name = row[3] ? row[3] : "";
        f.base_price = atoi(row[4]);
        f.image = row[5] ? row[5] : "";
        f.description = row[6] ? row[6] : "";
        list.push_back(f);
    }

    mysql_free_result(res);
    return list;
}

//把鱼放入鱼缸(in_tank=1)或捞出到背包(in_tank=0)：0 成功，-1 失败
int set_fish_in_tank(MYSQL* conn, const string& user, int fish_id, int in_tank)
{
    if (!conn) {
        qDebug() << "set_fish_in_tank error: mysql connection is null";
        return -1;
    }
    if (in_tank != 0 && in_tank != 1) {
        return -1;
    }

    string escuser = escape_str(conn, user);
    string sql = "UPDATE fish f JOIN user u ON u.id = f.user_id "
        "SET f.in_tank=" + to_string(in_tank) +
        " WHERE f.id=" + to_string(fish_id) + " AND u.username='" + escuser + "'";

    if (mysql_query(conn, sql.c_str()) != 0) {
        qDebug() << "set_fish_in_tank error:" << mysql_error(conn);
        return -1;
    }
    return 0;
}

//卖鱼：删掉这条鱼并按 fish_def.base_price 加金币（两条语句放一个事务）
//返回 0 成功，-1 数据库错误，-2 鱼不存在
int sell_fish(MYSQL* conn, const string& user, int fish_id)
{
    if (!conn) {
        qDebug() << "sell_fish error: mysql connection is null";
        return -1;
    }

    string escuser = escape_str(conn, user);

    if (mysql_query(conn, "START TRANSACTION") != 0) {
        qDebug() << "sell_fish error:" << mysql_error(conn);
        return -1;
    }

    // 先锁住这条鱼并取出售价
    string sel = "SELECT d.base_price FROM fish f JOIN fish_def d ON d.id = f.fish_def_id "
        "JOIN user u ON u.id = f.user_id "
        "WHERE f.id=" + to_string(fish_id) + " AND u.username='" + escuser + "' FOR UPDATE";
    if (mysql_query(conn, sel.c_str()) != 0) {
        qDebug() << "sell_fish error:" << mysql_error(conn);
        mysql_query(conn, "ROLLBACK");
        return -1;
    }

    MYSQL_RES* res = mysql_store_result(conn);
    if (!res) {
        qDebug() << "sell_fish error:" << mysql_error(conn);
        mysql_query(conn, "ROLLBACK");
        return -1;
    }

    MYSQL_ROW row = mysql_fetch_row(res);
    int price = (row && row[0] != nullptr) ? atoi(row[0]) : -1;
    mysql_free_result(res);

    if (price < 0) {
        mysql_query(conn, "ROLLBACK");
        return -2;
    }

    string del = "DELETE FROM fish WHERE id=" + to_string(fish_id);
    string upd = "UPDATE user SET coins = coins + " + to_string(price) +
        " WHERE username='" + escuser + "'";

    if (mysql_query(conn, del.c_str()) != 0 || mysql_query(conn, upd.c_str()) != 0) {
        qDebug() << "sell_fish error:" << mysql_error(conn);
        mysql_query(conn, "ROLLBACK");
        return -1;
    }

    if (mysql_query(conn, "COMMIT") != 0) {
        qDebug() << "sell_fish error:" << mysql_error(conn);
        mysql_query(conn, "ROLLBACK");
        return -1;
    }
    return 0;
}
