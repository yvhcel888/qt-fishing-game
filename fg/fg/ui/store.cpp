#include "ui.h"
#include "theme.h"
#include "sql/rod.h"
#include <QDir>
#include <QFrame>
#include <QScrollArea>

extern MYSQL* conn;

void to_store(const string& user)
{
    bg_widget* store_w = new bg_widget("");
    store_w->setWindowTitle("基于Qt与MySQL的钓鱼养成游戏设计与实现 - 鱼竿商店");
    store_w->setAttribute(Qt::WA_DeleteOnClose);
    store_w->resize(920, 680);

    QVBoxLayout* main_layout = new QVBoxLayout;
    main_layout->setContentsMargins(30, 22, 30, 22);
    main_layout->setSpacing(14);

    // 顶栏：标题 + 金币
    QLabel* title_l = new QLabel("鱼竿商店");
    title_l->setObjectName("pageTitle");
    QLabel* sub_l = new QLabel("挑选一根称手的鱼竿，装备后前往池塘垂钓");
    sub_l->setObjectName("subText");
    QVBoxLayout* title_vbl = new QVBoxLayout;
    title_vbl->setSpacing(2);
    title_vbl->addWidget(title_l);
    title_vbl->addWidget(sub_l);

    int coins = seclct_coin(conn, user);
    QLabel* coin = new QLabel(QString::fromUtf8("金币数量：") + QString::number(coins));
    coin->setObjectName("coinLabel");
    coin->setAlignment(Qt::AlignCenter);

    QHBoxLayout* top_hbl = new QHBoxLayout;
    top_hbl->addLayout(title_vbl);
    top_hbl->addStretch();
    top_hbl->addWidget(coin, 0, Qt::AlignVCenter);
    main_layout->addLayout(top_hbl);

    // 鱼竿列表（可滚动）
    QScrollArea* scroll = new QScrollArea;
    scroll->setWidgetResizable(true);
    scroll->setFrameShape(QFrame::NoFrame);
    scroll->setHorizontalScrollBarPolicy(Qt::ScrollBarAlwaysOff);
    scroll->viewport()->setObjectName("scrollViewport");
    scroll->viewport()->setAutoFillBackground(false);
    QWidget* list_w = new QWidget;
    list_w->setObjectName("listCanvas");
    list_w->setAutoFillBackground(false);
    QVBoxLayout* list_vbl = new QVBoxLayout(list_w);
    list_vbl->setContentsMargins(2, 2, 8, 2);
    list_vbl->setSpacing(12);

    int now_rod = get_user_rod(conn, user);
    vector<rod_info> rods = get_rods(conn);

    for (int i = 0; i < (int)rods.size(); i++)
    {
        rod_info r = rods[i];
        int owned = check_user_rod(conn, user, r.id);

        QFrame* row = new QFrame;
        row->setObjectName("rodCard");
        QHBoxLayout* row_bl = new QHBoxLayout(row);
        row_bl->setContentsMargins(16, 12, 18, 12);
        row_bl->setSpacing(16);

        QLabel* icon_l = new QLabel;
        icon_l->setFixedSize(100, 124);
        icon_l->setAlignment(Qt::AlignCenter);
        icon_l->setStyleSheet("background: rgba(0, 0, 0, 0.22); border-radius: 14px;");
        QString icon_path = asset_path(QString::fromStdString(r.icon));
        QPixmap pix(icon_path);
        if (!pix.isNull())
            icon_l->setPixmap(pix.scaledToHeight(112, Qt::SmoothTransformation));

        QVBoxLayout* info_bl = new QVBoxLayout;
        info_bl->setSpacing(4);
        QLabel* name_l = new QLabel(QString::fromStdString(r.name));
        name_l->setStyleSheet("font-size:18px; font-weight:700; color:#ffffff;");
        QLabel* price_l = new QLabel(QString("价格：") + QString::number(r.price) + " 金币");
        price_l->setStyleSheet("font-size:13px; font-weight:700; color:#ffd166;");
        QLabel* desc_l = new QLabel(QString::fromStdString(r.description));
        desc_l->setWordWrap(true);
        desc_l->setStyleSheet("font-size:13px; color:#a9d2e8;");
        info_bl->addWidget(name_l);
        info_bl->addWidget(price_l);
        info_bl->addWidget(desc_l);
        info_bl->addStretch();

        QPushButton* buy_pb = new QPushButton;
        buy_pb->setFixedSize(110, 40);
        buy_pb->setCursor(Qt::PointingHandCursor);
        if (now_rod == r.id)
        {
            buy_pb->setText("已装备");
            buy_pb->setEnabled(false);
            buy_pb->setCursor(Qt::ArrowCursor);
        }
        else if (owned == 1)
        {
            buy_pb->setText("装备");
        }
        else
        {
            buy_pb->setText("购买");
        }

        row_bl->addWidget(icon_l);
        row_bl->addLayout(info_bl, 1);
        row_bl->addWidget(buy_pb, 0, Qt::AlignVCenter);
        list_vbl->addWidget(row);

        QObject::connect(buy_pb, &QPushButton::clicked, [=]() {
            if (owned == -1)
            {
                QMessageBox::critical(store_w, "错误", "查询拥有状态失败");
                return;
            }

            if (owned == 1)
            {
                if (set_user_rod(conn, user, r.id) == 0)
                {
                    play_sound("coin.wav");
                    QMessageBox::information(store_w, "提示", "装备成功");
                    store_w->close();
                    to_store(user);
                }
                return;
            }

            int now_coins = seclct_coin(conn, user);
            if (now_coins < r.price)
            {
                QMessageBox::information(store_w, "提示", "金币不足");
                return;
            }

            if (add_user_rod(conn, user, r.id) != 0)
            {
                QMessageBox::critical(store_w, "错误", "入库失败");
                return;
            }

            if (r.price > 0)
            {
                if (update_coin(conn, user, r.price, "sub") != 0)
                {
                    QMessageBox::critical(store_w, "错误", "扣款失败");
                    return;
                }
            }

            if (set_user_rod(conn, user, r.id) == 0)
            {
                play_sound("coin.wav");
                QMessageBox::information(store_w, "提示", "购买成功");
                store_w->close();
                to_store(user);
            }
            else
            {
                QMessageBox::critical(store_w, "错误", "购买失败");
            }
            });
    }

    list_vbl->addStretch();
    scroll->setWidget(list_w);
    main_layout->addWidget(scroll, 1);

    QPushButton* back_pb = new QPushButton("返回");
    back_pb->setObjectName("ghostBtn");
    back_pb->setFixedSize(140, 40);
    back_pb->setCursor(Qt::PointingHandCursor);
    main_layout->addWidget(back_pb, 0, Qt::AlignHCenter);

    store_w->setLayout(main_layout);
    store_w->show();

    QObject::connect(back_pb, &QPushButton::clicked, [=]() {
        store_w->close();
        });
}
