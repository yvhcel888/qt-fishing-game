#include "ui.h"
#include "theme.h"
#include "tank.h"
#include "sql/fishtank.h"
#include <QFrame>
#include <QScrollArea>
#include <QMovie>
#include <QStyle>
#include <random>
using namespace std;

extern MYSQL* conn;

// 鱼缸视图：绘制鱼缸背景、光束、气泡和缸中游动的鱼
class tank_view : public QWidget
{
public:
    explicit tank_view(QWidget* parent = nullptr) : QWidget(parent)
    {
        setFixedSize(640, 480);
        m_bg = QPixmap(asset_path("assets/selected/background/fishbowl/fishbowl.png"));
        init_bubbles();

        m_timer = new QTimer(this);
        QObject::connect(m_timer, &QTimer::timeout, this, [this]() {
            step(0.033);
            update();
            });
        m_timer->start(33);
    }

    ~tank_view() override
    {
        clear_fish();
    }

    // 设置缸中鱼（只接收 in_tank=1 的鱼），重建游动的 QMovie
    void set_fish(const vector<user_fish_info>& list)
    {
        clear_fish();
        mt19937 rng(random_device{}());
        uniform_real_distribution<double> ux(k_min_x, k_max_x), uy(k_min_y, k_max_y);
        uniform_real_distribution<double> us(34.0, 62.0), usc(0.44, 0.58), up(0.0, 6.28);
        for (const auto& f : list)
        {
            fish_sprite s;
            s.movie = new QMovie(asset_path(QString::fromStdString(f.image)));
            s.movie->setCacheMode(QMovie::CacheAll);
            if (s.movie->isValid()) s.movie->start();
            s.x = ux(rng);
            s.y = uy(rng);
            // 初始位置尽量和已有的鱼错开，避免叠在一起
            for (int try_i = 0; try_i < 24; ++try_i)
            {
                bool too_close = false;
                for (const auto& o : m_fish)
                {
                    if (fabs(o.x - s.x) < 95.0 && fabs(o.y - s.y) < 80.0)
                    {
                        too_close = true;
                        break;
                    }
                }
                if (!too_close) break;
                s.x = ux(rng);
                s.y = uy(rng);
            }
            s.tx = ux(rng);
            s.ty = uy(rng);
            s.speed = us(rng);
            s.scale = usc(rng);
            s.phase = up(rng);
            s.flip = s.tx >= s.x ? 1 : -1;
            m_fish.push_back(s);
        }
    }

protected:
    void paintEvent(QPaintEvent*) override
    {
        QPainter p(this);
        p.setRenderHint(QPainter::Antialiasing);
        p.setRenderHint(QPainter::SmoothPixmapTransform);

        QPainterPath clip;
        clip.addRoundedRect(QRectF(2, 2, width() - 4, height() - 4), 22, 22);
        p.save();
        p.setClipPath(clip);

        // 鱼缸背景
        if (!m_bg.isNull())
            p.drawPixmap(rect(), m_bg.scaled(size(), Qt::IgnoreAspectRatio, Qt::SmoothTransformation));
        else
            p.fillRect(rect(), QColor("#0f5f78"));

        // 顶部洒下的光束
        for (int i = 0; i < 3; ++i)
        {
            double sway = sin(m_time * 0.45 + i * 1.9) * 26.0;
            double alpha = 0.08 + 0.04 * sin(m_time * 0.7 + i * 1.3);
            QPolygonF ray;
            double top_x = 250.0 + i * 55.0 + sway;
            double bot_x = 170.0 + i * 130.0 + sway * 2.2;
            ray << QPointF(top_x - 14, 8) << QPointF(top_x + 14, 8)
                << QPointF(bot_x + 74, height()) << QPointF(bot_x - 74, height());
            QLinearGradient g(0, 0, 0, height());
            g.setColorAt(0.0, QColor(220, 255, 255, static_cast<int>(alpha * 255)));
            g.setColorAt(1.0, QColor(220, 255, 255, 0));
            p.setPen(Qt::NoPen);
            p.setBrush(g);
            p.drawPolygon(ray);
        }

        // 气泡
        for (const auto& b : m_bubbles)
        {
            double bx = b.x + sin(m_time * 2.2 + b.phase) * 7.0;
            p.setPen(QPen(QColor(225, 250, 255, 150), 1.3));
            p.setBrush(QColor(225, 250, 255, 34));
            p.drawEllipse(QPointF(bx, b.y), b.r, b.r);
            p.setPen(Qt::NoPen);
            p.setBrush(QColor(255, 255, 255, 175));
            p.drawEllipse(QPointF(bx - b.r * 0.32, b.y - b.r * 0.32), b.r * 0.22 + 0.4, b.r * 0.22 + 0.4);
        }

        // 缸中的鱼：水平翻转朝向 + 上下浮动 + 轻微俯仰
        for (const auto& f : m_fish)
        {
            QPixmap pix = f.movie ? f.movie->currentPixmap() : QPixmap();
            if (pix.isNull()) continue;
            double bob = sin(m_time * 1.7 + f.phase) * 6.0;
            p.save();
            p.translate(f.x, f.y + bob);
            p.rotate(f.tilt);
            p.scale(f.flip * f.scale, f.scale);
            p.drawPixmap(QRectF(-100, -100, 200, 200), pix, QRectF(pix.rect()));
            p.restore();
        }

        // 没有鱼时的提示
        if (m_fish.empty())
        {
            QFont tip_font(QStringLiteral("Microsoft YaHei UI"), 13, QFont::Bold);
            p.setFont(tip_font);
            QString tip = QStringLiteral("鱼缸空空的，去钓几条鱼吧～");
            int tw = p.fontMetrics().horizontalAdvance(tip);
            QRectF tr((width() - tw) / 2.0 - 22, height() / 2.0 - 22, tw + 44, 44);
            p.setPen(QPen(QColor(140, 220, 255, 110), 1.4));
            p.setBrush(QColor(6, 20, 36, 160));
            p.drawRoundedRect(tr, 22, 22);
            p.setPen(QColor(234, 246, 255, 235));
            p.drawText(tr, Qt::AlignCenter, tip);
        }

        // 玻璃反光
        QLinearGradient refl(width() * 0.05, 0, width() * 0.42, height() * 0.55);
        refl.setColorAt(0.0, QColor(255, 255, 255, 30));
        refl.setColorAt(0.5, QColor(255, 255, 255, 10));
        refl.setColorAt(1.0, QColor(255, 255, 255, 0));
        p.fillRect(QRectF(0, 0, width() * 0.55, height() * 0.6), refl);
        p.restore();

        // 缸体描边
        p.setBrush(Qt::NoBrush);
        p.setPen(QPen(QColor(150, 232, 255, 150), 2.0));
        p.drawRoundedRect(QRectF(2, 2, width() - 4, height() - 4), 22, 22);
        p.setPen(QPen(QColor(0, 0, 0, 70), 1.0));
        p.drawRoundedRect(QRectF(4.5, 4.5, width() - 9, height() - 9), 20, 20);
    }

private:
    struct fish_sprite {
        QMovie* movie = nullptr;
        double x = 0.0, y = 0.0;
        double tx = 0.0, ty = 0.0;
        double speed = 50.0;
        double scale = 0.5;
        double phase = 0.0;
        double vy = 0.0;
        double tilt = 0.0;
        int flip = 1;
    };
    struct bubble {
        double x = 0.0, y = 0.0;
        double r = 2.0;
        double speed = 20.0;
        double phase = 0.0;
    };

    static constexpr double k_min_x = 155.0;
    static constexpr double k_max_x = 485.0;
    static constexpr double k_min_y = 110.0;
    static constexpr double k_max_y = 320.0;

    void init_bubbles()
    {
        mt19937 rng(7);
        uniform_real_distribution<double> u01(0.0, 1.0);
        for (int i = 0; i < 18; ++i)
        {
            bubble b;
            b.x = 130.0 + u01(rng) * 380.0;
            b.y = 60.0 + u01(rng) * 420.0;
            b.r = 1.8 + u01(rng) * 3.4;
            b.speed = 16.0 + u01(rng) * 32.0;
            b.phase = u01(rng) * 6.28;
            m_bubbles.push_back(b);
        }
    }

    void step(double dt)
    {
        m_time += dt;

        // 鱼：朝目标点游动，到达后随机换一个目标点
        uniform_real_distribution<double> ux(k_min_x, k_max_x), uy(k_min_y, k_max_y);
        for (auto& f : m_fish)
        {
            double dx = f.tx - f.x, dy = f.ty - f.y;
            double dist = sqrt(dx * dx + dy * dy);
            if (dist < 26.0)
            {
                f.tx = ux(m_rng);
                f.ty = uy(m_rng);
                continue;
            }
            double vx = dx / dist * f.speed;
            double vy = dy / dist * f.speed;
            f.x += vx * dt;
            f.y += vy * dt;
            f.flip = vx >= 0 ? 1 : -1;
            f.vy += (vy - f.vy) * 0.08;
            f.tilt = max(-10.0, min(10.0, f.vy * 0.22));
        }

        // 气泡：自下而上漂浮，到顶后回到底部
        for (auto& b : m_bubbles)
        {
            b.y -= b.speed * dt;
            if (b.y < -10.0)
            {
                b.y = height() + 10.0 + static_cast<double>(m_rng() % 40);
                b.x = 130.0 + static_cast<double>(m_rng() % 380);
            }
        }
    }

    void clear_fish()
    {
        for (auto& f : m_fish)
        {
            if (f.movie)
            {
                f.movie->stop();
                delete f.movie;
                f.movie = nullptr;
            }
        }
        m_fish.clear();
    }

    QPixmap m_bg;
    vector<fish_sprite> m_fish;
    vector<bubble> m_bubbles;
    mt19937 m_rng{ random_device{}() };
    QTimer* m_timer = nullptr;
    double m_time = 0.0;
};

// 鱼缸窗口：左侧看鱼，右侧管理缸中鱼 / 背包鱼（放入鱼缸、捞出、卖出）
class tank_window : public bg_widget
{
public:
    explicit tank_window(const string& user) : bg_widget(""), m_user(user)
    {
        setWindowTitle("基于Qt与MySQL的钓鱼养成游戏设计与实现 - 我的鱼缸");
        setFixedSize(1090, 690);
        setAttribute(Qt::WA_DeleteOnClose);

        QVBoxLayout* root_vbl = new QVBoxLayout(this);
        root_vbl->setContentsMargins(26, 20, 26, 20);
        root_vbl->setSpacing(10);

        // 顶栏：标题 + 金币
        QLabel* title_l = new QLabel("我的鱼缸");
        title_l->setObjectName("pageTitle");
        QLabel* sub_l = new QLabel("把钓到的鱼放入鱼缸，看它们在水中自在游动");
        sub_l->setObjectName("subText");
        QVBoxLayout* title_vbl = new QVBoxLayout;
        title_vbl->setSpacing(2);
        title_vbl->addWidget(title_l);
        title_vbl->addWidget(sub_l);

        m_coin_l = new QLabel;
        m_coin_l->setObjectName("coinLabel");
        m_coin_l->setAlignment(Qt::AlignCenter);

        QHBoxLayout* top_hbl = new QHBoxLayout;
        top_hbl->addLayout(title_vbl);
        top_hbl->addStretch();
        top_hbl->addWidget(m_coin_l, 0, Qt::AlignVCenter);
        root_vbl->addLayout(top_hbl);

        // 主体：左鱼缸 + 右管理面板
        QHBoxLayout* body_hbl = new QHBoxLayout;
        body_hbl->setSpacing(20);

        QVBoxLayout* left_vbl = new QVBoxLayout;
        left_vbl->setSpacing(8);
        m_view = new tank_view;
        left_vbl->addWidget(m_view, 0, Qt::AlignHCenter);
        m_count_l = new QLabel;
        m_count_l->setObjectName("subText");
        m_count_l->setAlignment(Qt::AlignCenter);
        left_vbl->addWidget(m_count_l);
        left_vbl->addStretch();
        body_hbl->addLayout(left_vbl);

        QFrame* panel = new QFrame;
        panel->setObjectName("glassCard");
        panel->setFixedWidth(370);
        QVBoxLayout* panel_vbl = new QVBoxLayout(panel);
        panel_vbl->setContentsMargins(14, 14, 10, 14);
        panel_vbl->setSpacing(8);

        QLabel* list_title_l = new QLabel("鱼群管理");
        list_title_l->setStyleSheet("font-size:16px; font-weight:700; color:#ffffff;");
        QLabel* list_hint_l = new QLabel("缸中鱼会在左侧游动；背包鱼可放入鱼缸或卖出换金币");
        list_hint_l->setObjectName("subText");
        list_hint_l->setWordWrap(true);
        panel_vbl->addWidget(list_title_l);
        panel_vbl->addWidget(list_hint_l);

        m_scroll = new QScrollArea;
        m_scroll->setWidgetResizable(true);
        m_scroll->setFrameShape(QFrame::NoFrame);
        m_scroll->setHorizontalScrollBarPolicy(Qt::ScrollBarAlwaysOff);
        m_scroll->viewport()->setObjectName("scrollViewport");
        m_scroll->viewport()->setAutoFillBackground(false);
        m_list_w = new QWidget;
        m_list_w->setObjectName("listCanvas");
        m_list_w->setAutoFillBackground(false);
        m_list_vbl = new QVBoxLayout(m_list_w);
        m_list_vbl->setContentsMargins(0, 0, 6, 0);
        m_list_vbl->setSpacing(8);
        m_scroll->setWidget(m_list_w);
        panel_vbl->addWidget(m_scroll, 1);

        QPushButton* back_pb = new QPushButton("返回");
        back_pb->setObjectName("ghostBtn");
        back_pb->setFixedHeight(38);
        back_pb->setCursor(Qt::PointingHandCursor);
        panel_vbl->addWidget(back_pb);

        body_hbl->addWidget(panel);
        root_vbl->addLayout(body_hbl, 1);
        setLayout(root_vbl);

        QObject::connect(back_pb, &QPushButton::clicked, this, &QWidget::close);
        reload();
    }

private:
    void reload()
    {
        vector<user_fish_info> list = get_user_fish(conn, m_user);
        int coins = seclct_coin(conn, m_user);
        m_coin_l->setText(QString("金币：") + QString::number(coins));

        vector<user_fish_info> in_tank, in_bag;
        for (const auto& f : list)
        {
            if (f.in_tank == 1) in_tank.push_back(f);
            else in_bag.push_back(f);
        }
        m_view->set_fish(in_tank);
        m_count_l->setText(QString("缸中鱼：%1 条    背包鱼：%2 条").arg((int)in_tank.size()).arg((int)in_bag.size()));

        // 清空旧列表（延迟销毁，避免在按钮点击回调里直接删掉按钮自身）
        while (QLayoutItem* item = m_list_vbl->takeAt(0))
        {
            if (QWidget* w = item->widget())
            {
                w->hide();
                w->deleteLater();
            }
            delete item;
        }

        auto add_section = [this](const QString& title, const vector<user_fish_info>& arr, bool in_tank_sec) {
            QLabel* sec_l = new QLabel(QString("%1（%2）").arg(title).arg((int)arr.size()));
            sec_l->setStyleSheet("font-size:14px; font-weight:700; color:#9fe6ff; padding-top:4px;");
            m_list_vbl->addWidget(sec_l);
            if (arr.empty())
            {
                QLabel* empty_l = new QLabel(in_tank_sec ? QStringLiteral("鱼缸里空空的，去钓鱼吧～") : QStringLiteral("背包里还没有鱼"));
                empty_l->setObjectName("subText");
                empty_l->setAlignment(Qt::AlignCenter);
                empty_l->setMinimumHeight(46);
                m_list_vbl->addWidget(empty_l);
                return;
            }
            for (const user_fish_info& f : arr)
            {
                QFrame* row = new QFrame;
                row->setObjectName("fishRow");
                QHBoxLayout* row_hbl = new QHBoxLayout(row);
                row_hbl->setContentsMargins(8, 8, 10, 8);
                row_hbl->setSpacing(10);

                QLabel* icon_l = new QLabel;
                icon_l->setFixedSize(44, 44);
                icon_l->setAlignment(Qt::AlignCenter);
                QPixmap pix(asset_path(QString::fromStdString(f.image)));
                if (!pix.isNull())
                    icon_l->setPixmap(pix.scaled(44, 44, Qt::KeepAspectRatio, Qt::SmoothTransformation));
                row_hbl->addWidget(icon_l);

                QVBoxLayout* info_vbl = new QVBoxLayout;
                info_vbl->setSpacing(1);
                QLabel* name_l = new QLabel(QString::fromStdString(f.name));
                name_l->setStyleSheet("font-size:14px; font-weight:700; color:#ffffff;");
                QLabel* price_l = new QLabel(QString("售价 %1 金币").arg(f.base_price));
                price_l->setStyleSheet("font-size:12px; color:#ffd166;");
                info_vbl->addWidget(name_l);
                info_vbl->addWidget(price_l);
                row_hbl->addLayout(info_vbl, 1);

                int fish_id = f.id;
                QString fish_name = QString::fromStdString(f.name);
                int price = f.base_price;

                if (in_tank_sec)
                {
                    QPushButton* take_pb = new QPushButton("捞出");
                    take_pb->setObjectName("smallGhostBtn");
                    take_pb->setCursor(Qt::PointingHandCursor);
                    row_hbl->addWidget(take_pb);
                    QObject::connect(take_pb, &QPushButton::clicked, this, [this, fish_id]() {
                        move_fish(fish_id, 0);
                        });
                }
                else
                {
                    QPushButton* put_pb = new QPushButton("放入鱼缸");
                    put_pb->setObjectName("smallBtn");
                    put_pb->setCursor(Qt::PointingHandCursor);
                    row_hbl->addWidget(put_pb);
                    QObject::connect(put_pb, &QPushButton::clicked, this, [this, fish_id]() {
                        move_fish(fish_id, 1);
                        });
                }

                QPushButton* sell_pb = new QPushButton("卖出");
                sell_pb->setObjectName("smallGoldBtn");
                sell_pb->setCursor(Qt::PointingHandCursor);
                row_hbl->addWidget(sell_pb);
                QObject::connect(sell_pb, &QPushButton::clicked, this, [this, fish_id, fish_name, price]() {
                    sell_fish_confirm(fish_id, fish_name, price);
                    });

                m_list_vbl->addWidget(row);
            }
            };
        add_section(QStringLiteral("缸中游动"), in_tank, true);
        add_section(QStringLiteral("背包待安置"), in_bag, false);
        m_list_vbl->addStretch();
    }

    // 放入鱼缸(1) / 捞出(0)
    void move_fish(int fish_id, int in_tank)
    {
        if (set_fish_in_tank(conn, m_user, fish_id, in_tank) == 0)
        {
            play_sound(in_tank == 1 ? "bubbles-single2.wav" : "bubbles-single1.wav");
            reload();
        }
        else
        {
            QMessageBox::critical(this, "错误", in_tank == 1 ? "放入鱼缸失败" : "捞出失败");
        }
    }

    // 卖鱼：确认后删鱼加金币
    void sell_fish_confirm(int fish_id, const QString& fish_name, int price)
    {
        if (QMessageBox::question(this, "卖鱼",
            QString("确定卖出【%1】吗？\n将获得 %2 金币。").arg(fish_name).arg(price)) != QMessageBox::Yes)
        {
            return;
        }
        int ret = sell_fish(conn, m_user, fish_id);
        if (ret == 0)
        {
            play_sound("coin.wav");
            reload();
        }
        else if (ret == -2)
        {
            QMessageBox::warning(this, "提示", "这条鱼已经不在啦");
            reload();
        }
        else
        {
            QMessageBox::critical(this, "错误", "卖出失败");
        }
    }

    string m_user;
    tank_view* m_view = nullptr;
    QLabel* m_coin_l = nullptr;
    QLabel* m_count_l = nullptr;
    QWidget* m_list_w = nullptr;
    QVBoxLayout* m_list_vbl = nullptr;
    QScrollArea* m_scroll = nullptr;
};

void to_tank(const string& user)
{
    tank_window* tw = new tank_window(user);
    tw->show();
}
