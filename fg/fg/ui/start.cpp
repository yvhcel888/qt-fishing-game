#include <iostream>
#include <string>
#include "sql/sql.h"
#include "sql/rod.h"
#include "ui.h"
#include "theme.h"
#include "tank.h"
#include <QFrame>
#include <QIcon>

using namespace std;
extern MYSQL* conn;

bool if_new(const string& user)
{
    if (!conn) return true;
    return select_nickname(conn, user).empty();
}

void create_old_player_ui(const string& user)
{
    string nickname = select_nickname(conn, user);
    string hi = "你好，" + nickname;

    bg_widget* op_main_w = new bg_widget("assets/selected/background/title/title_bg.png");
    op_main_w->setWindowTitle("基于Qt与MySQL的钓鱼养成游戏设计与实现 - 主界面");
    op_main_w->setAttribute(Qt::WA_DeleteOnClose);
    op_main_w->resize(880, 620);

    // 顶部信息栏：玩家昵称 + 金币
    QLabel* hi_l = new QLabel(QString::fromStdString(hi));
    hi_l->setObjectName("chipLabel");
    hi_l->setAlignment(Qt::AlignCenter);
    hi_l->setWordWrap(true);
    hi_l->setSizePolicy(QSizePolicy::Preferred, QSizePolicy::Fixed);

    QLabel* coin_l = new QLabel;
    coin_l->setObjectName("coinLabel");
    coin_l->setAlignment(Qt::AlignCenter);

    QHBoxLayout* top_hbl = new QHBoxLayout;
    top_hbl->addWidget(hi_l);
    top_hbl->addStretch();
    top_hbl->addWidget(coin_l);

    // 标题（正式项目名较长，单独调小字号避免超出窗口宽度）
    QLabel* title_l = new QLabel("基于Qt与MySQL的钓鱼养成游戏设计与实现");
    title_l->setObjectName("heroTitle");
    title_l->setStyleSheet("font-size:32px;");
    title_l->setAlignment(Qt::AlignCenter);
    QLabel* sub_l = new QLabel("抛竿碧波间  ·  静赏鱼缸梦");
    sub_l->setObjectName("heroSub");
    sub_l->setAlignment(Qt::AlignCenter);

    // 菜单按钮（原“我的背包”改为鱼缸）
    QPushButton* sfpb = new QPushButton("  开始钓鱼");
    QPushButton* my_pb = new QPushButton("  我的鱼缸");
    QPushButton* spb = new QPushButton("  鱼竿商店");
    sfpb->setIcon(QIcon(asset_path("assets/selected/ui/icon_explore.png")));
    my_pb->setIcon(QIcon(asset_path("assets/selected/ui/icon_tank.png")));
    spb->setIcon(QIcon(asset_path("assets/selected/ui/icon_shop.png")));
    for (QPushButton* b : { sfpb, my_pb, spb })
    {
        b->setObjectName("menuBtn");
        b->setFixedSize(340, 70);
        b->setIconSize(QSize(44, 44));
        b->setCursor(Qt::PointingHandCursor);
    }

    QVBoxLayout* main_layout = new QVBoxLayout;
    main_layout->setContentsMargins(40, 26, 40, 28);
    main_layout->setSpacing(12);
    main_layout->addLayout(top_hbl);
    main_layout->addStretch(1);
    main_layout->addWidget(title_l);
    main_layout->addWidget(sub_l);
    main_layout->addSpacing(14);
    main_layout->addWidget(sfpb, 0, Qt::AlignHCenter);
    main_layout->addWidget(my_pb, 0, Qt::AlignHCenter);
    main_layout->addWidget(spb, 0, Qt::AlignHCenter);
    main_layout->addStretch(1);

    // 底部当前装备的鱼竿
    QLabel* rod_l = new QLabel;
    rod_l->setObjectName("subText");
    rod_l->setAlignment(Qt::AlignCenter);
    main_layout->addWidget(rod_l);

    op_main_w->setLayout(main_layout);
    op_main_w->show();

    // 定时刷新金币和当前鱼竿（商店买竿、鱼缸卖鱼后自动更新）
    auto refresh_info = [=]() {
        if (!conn) return;
        int now_coins = seclct_coin(conn, user);
        coin_l->setText(QString("金币：") + QString::number(now_coins));
        int rod_id = get_user_rod(conn, user);
        vector<rod_info> rods = get_rods(conn);
        for (const auto& r : rods)
        {
            if (r.id == rod_id)
            {
                rod_l->setText(QString("当前装备：") + QString::fromStdString(r.name));
                break;
            }
        }
        };
    refresh_info();
    QTimer* refresh_timer = new QTimer(op_main_w);
    QObject::connect(refresh_timer, &QTimer::timeout, op_main_w, [=]() {
        if (op_main_w->isVisible()) refresh_info();
        });
    refresh_timer->start(1000);

    QObject::connect(spb, &QPushButton::clicked, [=]() {
        to_store(user);
        });
    QObject::connect(sfpb, &QPushButton::clicked, [=]() {
        select_map(conn, user);
        });
    QObject::connect(my_pb, &QPushButton::clicked, [=]() {
        to_tank(user);
        });
}

// 新玩家先写 nickname，检查重复，然后直接到 OldPlayerUI
void create_new_player_ui(const string& user)
{
    bg_widget* np_main_w = new bg_widget("assets/selected/background/title/title_bg.png");
    np_main_w->setWindowTitle("基于Qt与MySQL的钓鱼养成游戏设计与实现 - 设置昵称");
    np_main_w->setAttribute(Qt::WA_DeleteOnClose);
    np_main_w->resize(880, 620);

    QLabel* title_l = new QLabel("欢迎来到\n基于Qt与MySQL的\n钓鱼养成游戏设计与实现");
    title_l->setObjectName("heroTitle");
    title_l->setStyleSheet("font-size:22px;");
    title_l->setAlignment(Qt::AlignCenter);
    QLabel* sub_l = new QLabel("设置一个响亮的昵称，开启你的垂钓与养鱼之旅");
    sub_l->setObjectName("heroSub");
    sub_l->setAlignment(Qt::AlignCenter);

    QLabel* infol = new QLabel("提示：您还没有设置昵称，请设置！！");
    infol->setAlignment(Qt::AlignCenter);   // 文字居中
    infol->setWordWrap(true);               // 长了就换行，别撑宽
    infol->setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Fixed); // 垂直不抢空间
    infol->setStyleSheet("font-size:14px; color:#b9dcef;");

    QLabel* nnl = new QLabel("游戏昵称");
    nnl->setFixedWidth(72);
    QLineEdit* lenn = new QLineEdit;
    lenn->setPlaceholderText("输入游戏昵称");
    lenn->setFixedHeight(40);
    QPushButton* cpb = new QPushButton("确定");
    cpb->setObjectName("primaryBtn");
    cpb->setFixedSize(150, 40);
    cpb->setCursor(Qt::PointingHandCursor);

    QHBoxLayout* nnbl = new QHBoxLayout;
    nnbl->setSpacing(12);
    nnbl->addWidget(nnl);
    nnbl->addWidget(lenn, 1);

    QHBoxLayout* btn_hbl = new QHBoxLayout;
    btn_hbl->addStretch();
    btn_hbl->addWidget(cpb);
    btn_hbl->addStretch();

    QVBoxLayout* main_v = new QVBoxLayout;
    main_v->setContentsMargins(36, 30, 36, 30);
    main_v->setSpacing(14);
    main_v->addWidget(title_l);
    main_v->addWidget(sub_l);
    main_v->addSpacing(8);
    main_v->addWidget(infol);
    main_v->addLayout(nnbl);
    main_v->addLayout(btn_hbl);

    QFrame* card = new QFrame;
    card->setObjectName("glassCard");
    card->setFixedWidth(460);
    card->setLayout(main_v);

    QVBoxLayout* page_vbl = new QVBoxLayout;
    page_vbl->addStretch();
    page_vbl->addWidget(card, 0, Qt::AlignHCenter);
    page_vbl->addStretch();
    np_main_w->setLayout(page_vbl);
    np_main_w->show();
    lenn->setFocus();

    QObject::connect(cpb, &QPushButton::clicked, [=]() {
        string nickname = lenn->text().trimmed().toStdString();
        if (nickname.empty())
        {
            QMessageBox::warning(np_main_w, "提示", "昵称不能为空");
            return;
        }
        int s = check_nickname(conn, nickname);
        if (s == -1)
        {
            QMessageBox::critical(np_main_w, "错误", "数据库错误");
        }
        else if (s == 0)
        {
            if (add_nickname(conn, nickname, user) == 0)
            {
                QMessageBox::information(np_main_w, "提示", "昵称设置成功");
                create_old_player_ui(user);
                np_main_w->close();
            }
            else
            {
                QMessageBox::critical(np_main_w, "错误", "昵称设置失败");
            }
        }
        else
        {
            QMessageBox::information(np_main_w, "提示", "昵称已被占用");
        }
        });
    QObject::connect(lenn, &QLineEdit::returnPressed, cpb, &QPushButton::click);
}

void create_start(const string& user)
{
    if (if_new(user)) {
        create_new_player_ui(user);
    }
    else {
        create_old_player_ui(user);
    }
}
