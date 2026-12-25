#include "ui.h"
#include "theme.h"
#include "fishing.h"
#include "tank.h"
#include "sql/pond.h"
#include "sql/rod.h"
#include "sql/fish.h"
#include <QElapsedTimer>
#include <QMovie>
#include <QFrame>
#include <QFontMetrics>
#include <QKeyEvent>
#include <QPolygonF>
#include <random>
using namespace std;

extern MYSQL* conn;

static const int k_win_w = 800;
static const int k_win_h = 600;
static const int k_reel_bar_x = 96;
static const int k_reel_bar_y = 548;
static const int k_reel_bar_w = 608;
static const int k_reel_bar_h = 26;
static const double k_zone_half = 0.15;
static const double k_pi = 3.14159265358979323846;

static double clamp01(double v) { return v < 0.0 ? 0.0 : (v > 1.0 ? 1.0 : v); }
static double lerp_d(double a, double b, double t) { return a + (b - a) * t; }
static double ease_out(double t) { return 1.0 - (1.0 - t) * (1.0 - t); }

// 各鱼塘的抛竿落点范围（近点→远点，力度 0→1 从左往右对应从近到远）
struct pond_geometry { double near_x, near_y, far_x, far_y; };
static pond_geometry pond_geo(int id)
{
    switch (id)
    {
    case 1: return { 570, 432, 150, 390 };  // 晨露池塘
    case 2: return { 570, 434, 140, 392 };  // 雾隐湖
    case 3: return { 652, 438, 320, 402 };  // 珊瑚海湾
    default: return { 570, 430, 150, 388 }; // 星渊海沟
    }
}

// 浮漂：白底红头黄尾，pos 为水面锚点
static void draw_bobber(QPainter& p, const QPointF& pos, bool in_water)
{
    if (in_water)
    {
        p.setPen(Qt::NoPen);
        p.setBrush(QColor(0, 0, 0, 60));
        p.drawEllipse(QPointF(pos.x(), pos.y() + 1.5), 9.0, 3.2);
    }
    p.setPen(QPen(QColor(24, 34, 48, 210), 1.2));
    p.setBrush(QColor("#f2fbff"));
    p.drawEllipse(QPointF(pos.x(), pos.y() - 7.0), 6.0, 9.0);
    p.setPen(Qt::NoPen);
    p.setBrush(QColor("#ff5a4d"));
    p.drawEllipse(QPointF(pos.x(), pos.y() - 13.5), 4.4, 5.0);
    p.setPen(QPen(QColor("#ffe08a"), 2.2, Qt::SolidLine, Qt::RoundCap));
    p.drawLine(QPointF(pos.x(), pos.y() - 17.0), QPointF(pos.x(), pos.y() - 27.0));
}

// 钓鱼场景：蓄力→抛竿→等咬钩→提竿→遛鱼→上鱼
class fishing_scene : public QWidget
{
public:
    explicit fishing_scene(int pond_id, const string& user);

protected:
    void paintEvent(QPaintEvent*) override;
    void mousePressEvent(QMouseEvent* event) override;
    void mouseReleaseEvent(QMouseEvent* event) override;
    void mouseMoveEvent(QMouseEvent* event) override;
    void keyPressEvent(QKeyEvent* event) override;
    void keyReleaseEvent(QKeyEvent* event) override;

private:
    enum class phase { ready, charging, casting, waiting, bite, reeling, landing, result };
    struct ripple { double x, y, age, life, max_r; };
    struct splash { double x, y, age, life, size; };

    void init_ui();
    void go_back_to_ponds();
    void reset_to_ready();
    void begin_charge();
    void release_cast();
    void begin_bite();
    void strike();
    void begin_landing();
    void show_result();
    void fail(const QString& msg, const QString& sound);
    void step(double dt);
    double fish_pos() const;
    QPointF cast_target() const;
    QPointF rod_tip() const;
    double rod_angle() const;
    QPointF bobber_pos() const;
    void spawn_ripple(double x, double y, double max_r, double life);
    void spawn_splash(double x, double y, double size);

    void draw_bg(QPainter& p);
    void draw_water_fx(QPainter& p);
    void draw_line_and_bobber(QPainter& p);
    void draw_rod(QPainter& p);
    void draw_catch_fx(QPainter& p);
    void draw_hud(QPainter& p);
    void draw_reel_panel(QPainter& p);
    void draw_pill(QPainter& p, const QRectF& r, const QColor& bg, const QColor& border, double radius);

    // 数据
    int m_pond_id = 1;
    string m_user;
    string m_pond_name;
    string m_pond_desc;
    QPixmap m_bg;
    QPixmap m_rod_scaled;
    QPixmap m_splash_sheet;
    vector<fish_def_info> m_fish_pool;
    pond_geometry m_geo{ 570, 432, 150, 390 };
    mt19937 m_rng;

    // 状态
    phase m_phase = phase::ready;
    double m_time = 0.0;
    double m_phase_t = 0.0;
    double m_power = 0.0;
    bool m_mouse_hold = false;
    bool m_key_hold = false;
    QPointF m_mouse{ 400, 300 };

    // 抛竿 / 浮漂
    double m_cast_dur = 0.48;
    QPointF m_cast_from;
    QPointF m_cast_to;
    double m_bite_at = 2.4;
    double m_next_nibble = 0.8;
    double m_nibble_t = -10.0;

    // 遛鱼
    double m_zone_x = 0.5;
    double m_reel_progress = 0.35;
    double m_reel_t = 0.0;
    double m_reel_ripple_t = 0.0;

    // 上鱼
    int m_catch_idx = -1;
    QMovie* m_fly_movie = nullptr;
    QPointF m_land_from;
    QPointF m_land_to{ 400, 240 };
    bool m_add_ok = true;

    // 特效
    vector<ripple> m_ripples;
    vector<splash> m_splashes;
    QString m_toast;
    double m_toast_t = 0.0;
    double m_toast_life = 1.8;

    // 控件
    QPushButton* m_back_pb = nullptr;
    QFrame* m_card = nullptr;
    QLabel* m_card_fish_l = nullptr;
    QMovie* m_card_movie = nullptr;
    QLabel* m_card_name_l = nullptr;
    QLabel* m_card_price_l = nullptr;
    QLabel* m_card_desc_l = nullptr;
    QLabel* m_card_status_l = nullptr;
    QTimer* m_timer = nullptr;
    QElapsedTimer m_clock;
};

fishing_scene::fishing_scene(int pond_id, const string& user)
    : m_pond_id(pond_id), m_user(user), m_rng(random_device{}())
{
    setFixedSize(k_win_w, k_win_h);
    setAttribute(Qt::WA_DeleteOnClose);
    setMouseTracking(true);
    setFocusPolicy(Qt::StrongFocus);

    // 鱼塘信息与背景
    vector<pond_info> ponds = get_pond(conn);
    for (const auto& p : ponds)
    {
        if (p.id == m_pond_id)
        {
            m_pond_name = p.name;
            m_pond_desc = p.description;
            m_bg = QPixmap(asset_path(QString::fromStdString(p.bg_image)));
            break;
        }
    }
    m_geo = pond_geo(m_pond_id);
    m_fish_pool = get_pond_fish(conn, m_pond_id);
    setWindowTitle("基于Qt与MySQL的钓鱼养成游戏设计与实现 - " + QString::fromStdString(m_pond_name));

    // 当前装备的鱼竿
    int rod_id = get_user_rod(conn, m_user);
    vector<rod_info> rods = get_rods(conn);
    for (const auto& r : rods)
    {
        if (r.id == rod_id)
        {
            QPixmap rod(asset_path(QString::fromStdString(r.icon)));
            if (!rod.isNull()) m_rod_scaled = rod.scaledToHeight(470, Qt::SmoothTransformation);
            break;
        }
    }
    m_splash_sheet = QPixmap(asset_path("assets/selected/fx/oga_splash_2.png"));

    init_ui();

    m_clock.start();
    m_timer = new QTimer(this);
    QObject::connect(m_timer, &QTimer::timeout, this, [this]() {
        double dt = m_clock.restart() / 1000.0;
        if (dt > 0.05) dt = 0.05;
        step(dt);
        update();
        });
    m_timer->start(16);
    setFocus();
}

void fishing_scene::init_ui()
{
    // 左上角返回按钮
    m_back_pb = new QPushButton("返回鱼塘", this);
    m_back_pb->setObjectName("ghostBtn");
    m_back_pb->setFixedSize(96, 34);
    m_back_pb->move(k_win_w - 112, 16);
    m_back_pb->setCursor(Qt::PointingHandCursor);
    QObject::connect(m_back_pb, &QPushButton::clicked, this, [this]() {
        go_back_to_ponds();
        });

    // 上鱼结算卡片
    m_card = new QFrame(this);
    m_card->setObjectName("resultCard");
    m_card->setFixedWidth(440);
    QVBoxLayout* card_vbl = new QVBoxLayout(m_card);
    card_vbl->setContentsMargins(26, 20, 26, 22);
    card_vbl->setSpacing(8);

    QLabel* tip_l = new QLabel(QStringLiteral("上鱼啦！"));
    tip_l->setAlignment(Qt::AlignCenter);
    tip_l->setStyleSheet("font-size:24px; font-weight:800; color:#ffd166;");

    m_card_fish_l = new QLabel;
    m_card_fish_l->setFixedSize(168, 168);
    m_card_fish_l->setAlignment(Qt::AlignCenter);
    m_card_movie = new QMovie(this);
    m_card_movie->setCacheMode(QMovie::CacheAll);
    m_card_fish_l->setMovie(m_card_movie);

    m_card_name_l = new QLabel;
    m_card_name_l->setAlignment(Qt::AlignCenter);
    m_card_name_l->setStyleSheet("font-size:20px; font-weight:800; color:#ffffff;");
    m_card_price_l = new QLabel;
    m_card_price_l->setAlignment(Qt::AlignCenter);
    m_card_price_l->setStyleSheet("font-size:14px; font-weight:700; color:#ffd166;");
    m_card_desc_l = new QLabel;
    m_card_desc_l->setAlignment(Qt::AlignCenter);
    m_card_desc_l->setWordWrap(true);
    m_card_desc_l->setFixedWidth(380);
    m_card_desc_l->setStyleSheet("font-size:13px; color:#b9dcef;");
    m_card_status_l = new QLabel;
    m_card_status_l->setAlignment(Qt::AlignCenter);
    m_card_status_l->setWordWrap(true);
    m_card_status_l->setFixedWidth(380);
    m_card_status_l->setStyleSheet("font-size:12px; color:#8fd8f2;");

    QPushButton* again_pb = new QPushButton("继续钓鱼");
    again_pb->setObjectName("primaryBtn");
    again_pb->setFixedHeight(38);
    again_pb->setCursor(Qt::PointingHandCursor);
    QPushButton* tank_pb = new QPushButton("打开鱼缸");
    tank_pb->setObjectName("ghostBtn");
    tank_pb->setFixedHeight(38);
    tank_pb->setCursor(Qt::PointingHandCursor);
    QPushButton* pond_pb = new QPushButton("返回鱼塘");
    pond_pb->setObjectName("ghostBtn");
    pond_pb->setFixedHeight(38);
    pond_pb->setCursor(Qt::PointingHandCursor);

    QHBoxLayout* btn_hbl = new QHBoxLayout;
    btn_hbl->setSpacing(10);
    btn_hbl->addWidget(again_pb);
    btn_hbl->addWidget(tank_pb);
    btn_hbl->addWidget(pond_pb);

    card_vbl->addWidget(tip_l);
    card_vbl->addWidget(m_card_fish_l, 0, Qt::AlignHCenter);
    card_vbl->addWidget(m_card_name_l);
    card_vbl->addWidget(m_card_price_l);
    card_vbl->addWidget(m_card_desc_l);
    card_vbl->addWidget(m_card_status_l);
    card_vbl->addSpacing(6);
    card_vbl->addLayout(btn_hbl);
    m_card->hide();

    QObject::connect(again_pb, &QPushButton::clicked, this, [this]() {
        m_card->hide();
        reset_to_ready();
        setFocus();
        });
    QObject::connect(tank_pb, &QPushButton::clicked, this, [this]() {
        to_tank(m_user);
        });
    QObject::connect(pond_pb, &QPushButton::clicked, this, [this]() {
        go_back_to_ponds();
        });
}

void fishing_scene::go_back_to_ponds()
{
    select_map(conn, m_user);
    close();
}

void fishing_scene::reset_to_ready()
{
    m_phase = phase::ready;
    m_phase_t = 0.0;
    m_power = 0.0;
    m_mouse_hold = false;
    m_key_hold = false;
    m_nibble_t = -10.0;
    m_catch_idx = -1;
    if (m_fly_movie) m_fly_movie->stop();
}

void fishing_scene::begin_charge()
{
    if (m_phase != phase::ready) return;
    m_phase = phase::charging;
    m_phase_t = 0.0;
    m_power = 0.0;
}

void fishing_scene::release_cast()
{
    if (m_phase != phase::charging) return;
    m_cast_from = rod_tip();
    m_cast_to = cast_target();
    m_phase = phase::casting;
    m_phase_t = 0.0;
    m_mouse_hold = false;
    m_key_hold = false;
    play_sound("cursor_select.wav");
}

void fishing_scene::begin_bite()
{
    m_phase = phase::bite;
    m_phase_t = 0.0;
    m_nibble_t = -10.0;
    play_sound("point_special.wav");
    spawn_splash(m_cast_to.x(), m_cast_to.y() + 2, 118);
    spawn_ripple(m_cast_to.x(), m_cast_to.y() + 2, 62, 1.0);
}

void fishing_scene::strike()
{
    if (m_phase != phase::bite) return;
    if (m_fish_pool.empty())
    {
        fail(QStringLiteral("这个鱼塘里好像没有鱼…"), "uhoh.wav");
        return;
    }

    // 咬钩后随机定下这一竿的鱼
    m_catch_idx = static_cast<int>(m_rng() % m_fish_pool.size());
    if (m_fly_movie)
    {
        m_fly_movie->stop();
        delete m_fly_movie;
        m_fly_movie = nullptr;
    }
    m_fly_movie = new QMovie(asset_path(QString::fromStdString(m_fish_pool[m_catch_idx].image)), QByteArray(), this);
    m_fly_movie->setCacheMode(QMovie::CacheAll);
    m_fly_movie->start();

    m_phase = phase::reeling;
    m_phase_t = 0.0;
    m_reel_t = 0.0;
    m_reel_progress = 0.35;
    m_zone_x = clamp01((m_mouse.x() - k_reel_bar_x) / static_cast<double>(k_reel_bar_w));
    m_reel_ripple_t = 0.0;
    spawn_splash(m_cast_to.x(), m_cast_to.y() + 2, 96);
    play_sound("reel.wav");
}

void fishing_scene::begin_landing()
{
    m_phase = phase::landing;
    m_phase_t = 0.0;
    m_land_from = QPointF(m_cast_to.x(), m_cast_to.y());
    spawn_splash(m_cast_to.x(), m_cast_to.y() + 2, 140);
    spawn_ripple(m_cast_to.x(), m_cast_to.y() + 2, 82, 1.1);
    play_sound("splash.wav");

    // 上鱼先进背包（in_tank=0），之后可在鱼缸里放入鱼缸或卖出
    m_add_ok = (m_catch_idx >= 0 && add_fish(conn, m_user, m_fish_pool[m_catch_idx].id) == 0);
}

void fishing_scene::show_result()
{
    m_phase = phase::result;
    m_phase_t = 0.0;
    if (m_catch_idx < 0) return;

    const fish_def_info& f = m_fish_pool[m_catch_idx];
    m_card_name_l->setText(QString::fromStdString(f.name));
    m_card_price_l->setText(QString("价值 %1 金币").arg(f.base_price));
    m_card_desc_l->setText(QString::fromStdString(f.description));
    m_card_status_l->setText(m_add_ok ? QStringLiteral("已放入背包，可在鱼缸中放入鱼缸欣赏或卖出")
        : QStringLiteral("保存到背包失败，请检查数据库连接"));
    m_card_movie->stop();
    m_card_movie->setFileName(asset_path(QString::fromStdString(f.image)));
    m_card_movie->start();
    m_card->adjustSize();
    m_card->move((k_win_w - m_card->width()) / 2, (k_win_h - m_card->height()) / 2 - 4);
    m_card->show();
    m_card->raise();
    play_sound("fanfare.wav");
}

void fishing_scene::fail(const QString& msg, const QString& sound)
{
    if (!sound.isEmpty()) play_sound(sound);
    m_toast = msg;
    m_toast_t = 0.0;
    m_toast_life = 1.8;
    reset_to_ready();
}

double fishing_scene::fish_pos() const
{
    double v = 0.5 + 0.34 * sin(m_reel_t * 1.25 + 0.6) + 0.14 * sin(m_reel_t * 2.75 + 1.3);
    return max(0.03, min(0.97, v));
}

QPointF fishing_scene::cast_target() const
{
    return QPointF(lerp_d(m_geo.near_x, m_geo.far_x, m_power), lerp_d(m_geo.near_y, m_geo.far_y, m_power));
}

double fishing_scene::rod_angle() const
{
    switch (m_phase)
    {
    case phase::ready: return -50.0 + sin(m_time * 1.1) * 1.2;
    case phase::charging: return lerp_d(-50.0, -14.0, m_power) + sin(m_time * 22.0) * 0.8;
    case phase::casting:
    {
        double u = clamp01(m_phase_t / m_cast_dur);
        if (u < 0.35) return lerp_d(-14.0, -70.0, ease_out(u / 0.35));
        return lerp_d(-70.0, -52.0, ease_out((u - 0.35) / 0.65));
    }
    case phase::waiting: return -52.0 + sin(m_time * 0.9) * 1.3;
    case phase::bite: return -52.0 + sin(m_time * 38.0) * 1.6;
    case phase::reeling: return -60.0 - m_reel_progress * 6.0 + sin(m_time * 17.0) * 1.8;
    case phase::landing:
    {
        double u = clamp01(m_phase_t / 1.0);
        return lerp_d(-64.0, -24.0, ease_out(u)) + sin(m_phase_t * 25.0) * (1.0 - u) * 1.5;
    }
    default: return -50.0;
    }
}

QPointF fishing_scene::rod_tip() const
{
    const double rod_len = m_rod_scaled.isNull() ? 470.0 : static_cast<double>(m_rod_scaled.height());
    const double a = rod_angle() * k_pi / 180.0;
    return QPointF(770.0 + sin(a) * rod_len, 622.0 - cos(a) * rod_len);
}

QPointF fishing_scene::bobber_pos() const
{
    if (m_phase == phase::casting)
    {
        double u = clamp01(m_phase_t / m_cast_dur);
        double arc = sin(k_pi * u) * (110.0 + 60.0 * m_power);
        return QPointF(lerp_d(m_cast_from.x(), m_cast_to.x(), u),
            lerp_d(m_cast_from.y(), m_cast_to.y(), u) - arc);
    }
    if (m_phase == phase::waiting)
    {
        double dip = 0.0;
        double age = m_phase_t - m_nibble_t;
        if (age >= 0.0 && age < 0.38) dip = 7.0 * sin(age / 0.38 * k_pi);
        return QPointF(m_cast_to.x(), m_cast_to.y() + sin(m_time * 2.4) * 2.0 + dip);
    }
    if (m_phase == phase::bite)
    {
        return QPointF(m_cast_to.x() + sin(m_time * 46.0) * 3.5,
            m_cast_to.y() + 9.0 + sin(m_time * 33.0) * 3.0);
    }
    if (m_phase == phase::reeling)
    {
        return QPointF(m_cast_to.x() + sin(m_reel_t * 6.3) * 16.0,
            m_cast_to.y() + 4.0 + sin(m_reel_t * 9.0) * 2.5);
    }
    return m_cast_to;
}

void fishing_scene::spawn_ripple(double x, double y, double max_r, double life)
{
    ripple r;
    r.x = x;
    r.y = y;
    r.age = 0.0;
    r.life = life;
    r.max_r = max_r;
    m_ripples.push_back(r);
}

void fishing_scene::spawn_splash(double x, double y, double size)
{
    splash s;
    s.x = x;
    s.y = y;
    s.age = 0.0;
    s.life = 0.42;
    s.size = size;
    m_splashes.push_back(s);
}

void fishing_scene::step(double dt)
{
    m_time += dt;
    m_phase_t += dt;

    if (!m_toast.isEmpty())
    {
        m_toast_t += dt;
        if (m_toast_t >= m_toast_life) m_toast.clear();
    }

    // 特效生命周期
    for (auto& r : m_ripples) r.age += dt;
    m_ripples.erase(remove_if(m_ripples.begin(), m_ripples.end(),
        [](const ripple& r) { return r.age >= r.life; }), m_ripples.end());
    for (auto& s : m_splashes) s.age += dt;
    m_splashes.erase(remove_if(m_splashes.begin(), m_splashes.end(),
        [](const splash& s) { return s.age >= s.life; }), m_splashes.end());

    switch (m_phase)
    {
    case phase::charging:
    {
        // 蓄力条来回摆动：0→1→0 循环
        double tri = fmod(m_phase_t * 1.05, 2.0);
        m_power = tri <= 1.0 ? tri : 2.0 - tri;
        break;
    }
    case phase::casting:
    {
        if (m_phase_t >= m_cast_dur)
        {
            m_phase = phase::waiting;
            m_phase_t = 0.0;
            play_sound("splash.wav");
            spawn_splash(m_cast_to.x(), m_cast_to.y() + 2, 86);
            spawn_ripple(m_cast_to.x(), m_cast_to.y() + 2, 46, 0.9);
            spawn_ripple(m_cast_to.x(), m_cast_to.y() + 2, 28, 0.7);
            m_bite_at = 1.3 + static_cast<double>(m_rng() % 2800) / 1000.0;
            m_next_nibble = 0.7 + static_cast<double>(m_rng() % 400) / 1000.0;
        }
        break;
    }
    case phase::waiting:
    {
        if (m_phase_t >= m_bite_at)
        {
            begin_bite();
            break;
        }
        // 咬钩前的小试探：浮漂轻点、泛小水纹
        if (m_phase_t >= m_next_nibble && m_phase_t < m_bite_at - 0.3)
        {
            m_nibble_t = m_phase_t;
            spawn_ripple(m_cast_to.x(), m_cast_to.y() + 2, 20, 0.55);
            m_next_nibble = m_phase_t + 0.55 + static_cast<double>(m_rng() % 50) / 100.0;
        }
        break;
    }
    case phase::bite:
    {
        if (m_phase_t >= 1.6)
        {
            fail(QStringLiteral("反应慢了一步，鱼儿吐钩跑掉了…"), "uhoh.wav");
        }
        break;
    }
    case phase::reeling:
    {
        m_reel_t += dt;
        bool in_zone = fabs(fish_pos() - m_zone_x) <= k_zone_half;
        m_reel_progress += (in_zone ? 0.30 : -0.21) * dt;
        m_reel_progress = clamp01(m_reel_progress);

        // 遛鱼时的水纹扰动
        m_reel_ripple_t -= dt;
        if (m_reel_ripple_t <= 0.0)
        {
            QPointF b = bobber_pos();
            spawn_ripple(b.x(), m_cast_to.y() + 2, 24, 0.55);
            m_reel_ripple_t = 0.28;
        }

        if (m_reel_progress >= 1.0)
        {
            begin_landing();
        }
        else if (m_reel_progress <= 0.0)
        {
            fail(QStringLiteral("收线失败，鱼儿挣脱游走了…"), "uhoh.wav");
        }
        break;
    }
    case phase::landing:
    {
        if (m_phase_t >= 1.0) show_result();
        break;
    }
    default:
        break;
    }
}

void fishing_scene::mousePressEvent(QMouseEvent* event)
{
    setFocus();
    if (event->button() != Qt::LeftButton)
    {
        QWidget::mousePressEvent(event);
        return;
    }
    if (m_phase == phase::ready)
    {
        m_mouse_hold = true;
        begin_charge();
    }
    else if (m_phase == phase::bite)
    {
        strike();
    }
    else if (m_phase == phase::waiting)
    {
        fail(QStringLiteral("提竿太早了，鱼还没咬钩呢…"), "bloop.wav");
    }
}

void fishing_scene::mouseReleaseEvent(QMouseEvent* event)
{
    if (event->button() == Qt::LeftButton && m_phase == phase::charging && m_mouse_hold)
    {
        release_cast();
    }
}

void fishing_scene::mouseMoveEvent(QMouseEvent* event)
{
    m_mouse = event->position();
    if (m_phase == phase::reeling)
    {
        m_zone_x = clamp01((m_mouse.x() - k_reel_bar_x) / static_cast<double>(k_reel_bar_w));
    }
}

void fishing_scene::keyPressEvent(QKeyEvent* event)
{
    if (event->key() == Qt::Key_Space)
    {
        if (!event->isAutoRepeat())
        {
            if (m_phase == phase::ready)
            {
                m_key_hold = true;
                begin_charge();
            }
            else if (m_phase == phase::bite)
            {
                strike();
            }
            else if (m_phase == phase::waiting)
            {
                fail(QStringLiteral("提竿太早了，鱼还没咬钩呢…"), "bloop.wav");
            }
        }
        return;
    }
    QWidget::keyPressEvent(event);
}

void fishing_scene::keyReleaseEvent(QKeyEvent* event)
{
    if (event->key() == Qt::Key_Space && !event->isAutoRepeat())
    {
        if (m_phase == phase::charging && m_key_hold) release_cast();
        return;
    }
    QWidget::keyReleaseEvent(event);
}

void fishing_scene::draw_pill(QPainter& p, const QRectF& r, const QColor& bg, const QColor& border, double radius)
{
    p.setPen(QPen(border, 1.4));
    p.setBrush(bg);
    p.drawRoundedRect(r, radius, radius);
}

void fishing_scene::draw_bg(QPainter& p)
{
    if (!m_bg.isNull())
    {
        p.drawPixmap(rect(), m_bg.scaled(size(), Qt::IgnoreAspectRatio, Qt::SmoothTransformation));
    }
    else
    {
        QLinearGradient g(0, 0, 0, height());
        g.setColorAt(0.0, QColor("#123a5c"));
        g.setColorAt(1.0, QColor("#08203a"));
        p.fillRect(rect(), g);
    }
}

void fishing_scene::draw_water_fx(QPainter& p)
{
    // 水纹圈（透视压扁的椭圆）
    for (const auto& r : m_ripples)
    {
        double u = clamp01(r.age / r.life);
        double rad = r.max_r * ease_out(u);
        int alpha = static_cast<int>((1.0 - u) * 175);
        p.setBrush(Qt::NoBrush);
        p.setPen(QPen(QColor(225, 248, 255, alpha), 2.0));
        p.drawEllipse(QPointF(r.x, r.y), rad, rad * 0.36);
    }

    // 水花动画（fx/oga_splash_2.png 四帧）
    for (const auto& s : m_splashes)
    {
        double u = clamp01(s.age / s.life);
        int frame = min(3, static_cast<int>(u * 4.0));
        if (!m_splash_sheet.isNull())
        {
            QRectF src(frame * 32.0, 0.0, 32.0, 32.0);
            double sz = s.size * (0.72 + 0.28 * u);
            p.setOpacity(u > 0.72 ? (1.0 - u) / 0.28 : 1.0);
            p.drawPixmap(QRectF(s.x - sz / 2.0, s.y + 4.0 - sz * 0.74, sz, sz), m_splash_sheet, src);
            p.setOpacity(1.0);
        }
    }
}

void fishing_scene::draw_line_and_bobber(QPainter& p)
{
    QPointF tip = rod_tip();

    if (m_phase == phase::ready || m_phase == phase::charging)
    {
        // 未抛竿：鱼线自然垂下，末端一个小钩
        QPointF end(tip.x() + sin(m_time * 2.0) * 2.0, tip.y() + 36.0);
        p.setPen(QPen(QColor(235, 248, 255, 190), 1.5));
        p.drawLine(tip, end);
        p.setPen(QPen(QColor(235, 248, 255, 220), 2.0));
        p.setBrush(Qt::NoBrush);
        p.drawArc(QRectF(end.x() - 6, end.y() - 2, 8, 8), 0, 220 * 16);
        return;
    }

    if (m_phase == phase::casting)
    {
        QPointF b = bobber_pos();
        p.setPen(QPen(QColor(235, 248, 255, 210), 1.6));
        p.drawLine(tip, b - QPointF(0, 16));
        draw_bobber(p, b, false);
        return;
    }

    if (m_phase == phase::waiting || m_phase == phase::bite || m_phase == phase::reeling)
    {
        QPointF b = bobber_pos();

        // 遛鱼时水下挣扎的鱼影
        if (m_phase == phase::reeling)
        {
            p.save();
            p.setOpacity(0.30);
            p.setPen(Qt::NoPen);
            p.setBrush(QColor("#081c2c"));
            double fx = b.x() - 14.0 + sin(m_reel_t * 5.0) * 10.0;
            double fy = b.y() + 26.0;
            p.drawEllipse(QPointF(fx, fy), 26.0, 10.0);
            QPolygonF tail;
            tail << QPointF(fx + 22, fy)
                << QPointF(fx + 38, fy - 11 + sin(m_reel_t * 9.0) * 4.0)
                << QPointF(fx + 38, fy + 11 - sin(m_reel_t * 9.0) * 4.0);
            p.drawPolygon(tail);
            p.restore();
        }

        double sag = 15.0;
        if (m_phase == phase::bite) sag = 3.0;
        else if (m_phase == phase::reeling) sag = 1.2;

        QPointF end(b.x(), b.y() - 18.0);
        QPointF mid = (tip + end) / 2.0;
        QPointF ctrl(mid.x() + sin(m_time * 1.7) * (m_phase == phase::waiting ? 5.0 : 2.0), mid.y() + sag * 2.0);
        QPainterPath path;
        path.moveTo(tip);
        path.quadTo(ctrl, end);
        p.setPen(QPen(QColor(235, 248, 255, 215), 1.6));
        p.setBrush(Qt::NoBrush);
        p.drawPath(path);
        draw_bobber(p, b, true);
    }
}

void fishing_scene::draw_rod(QPainter& p)
{
    if (m_rod_scaled.isNull()) return;
    const int w = m_rod_scaled.width();
    const int h = m_rod_scaled.height();
    p.save();
    p.translate(770.0, 622.0);
    p.rotate(rod_angle());
    p.drawPixmap(QRectF(-w / 2.0, -h, w, h), m_rod_scaled, QRectF(m_rod_scaled.rect()));
    p.restore();
}

void fishing_scene::draw_catch_fx(QPainter& p)
{
    if (m_phase != phase::landing || m_catch_idx < 0 || !m_fly_movie) return;
    double u = clamp01(m_phase_t / 1.0);
    QPointF pos(lerp_d(m_land_from.x(), m_land_to.x(), ease_out(u)),
        lerp_d(m_land_from.y(), m_land_to.y(), u) - sin(k_pi * u) * 150.0);
    QPixmap fp = m_fly_movie->currentPixmap();
    if (fp.isNull()) return;
    double sc = lerp_d(0.45, 0.82, ease_out(u));
    double w = fp.width() * sc;
    double h = fp.height() * sc;
    p.save();
    p.translate(pos);
    p.rotate(sin(u * k_pi) * 14.0);
    p.setOpacity(u > 0.8 ? (1.0 - u) / 0.2 : 1.0);
    p.drawPixmap(QRectF(-w / 2.0, -h / 2.0, w, h), fp, QRectF(fp.rect()));
    p.restore();
}

void fishing_scene::draw_reel_panel(QPainter& p)
{
    // 面板底
    QRectF panel_r(70, 502, 660, 84);
    draw_pill(p, panel_r, QColor(6, 20, 36, 205), QColor(140, 220, 255, 120), 16);

    // 收线进度
    QFont tag_font(QStringLiteral("Microsoft YaHei UI"), 9, QFont::Bold);
    tag_font.setPixelSize(13);
    p.setFont(tag_font);
    p.setPen(QColor(207, 236, 250));
    p.drawText(QRectF(panel_r.left() + 16, panel_r.top() + 8, 80, 20), Qt::AlignVCenter | Qt::AlignLeft, "收线进度");

    QRectF prog_r(panel_r.left() + 100, panel_r.top() + 12, 470, 12);
    draw_pill(p, prog_r, QColor(255, 255, 255, 36), QColor(255, 255, 255, 30), 6);
    double pw = (prog_r.width() - 4) * m_reel_progress;
    if (pw > 0.5)
    {
        QRectF fill_r(prog_r.left() + 2, prog_r.top() + 2, pw, prog_r.height() - 4);
        QLinearGradient gr(fill_r.left(), 0, prog_r.right(), 0);
        gr.setColorAt(0.0, QColor("#4fe0ff"));
        gr.setColorAt(1.0, QColor("#ffd166"));
        p.setPen(Qt::NoPen);
        p.setBrush(gr);
        p.drawRoundedRect(fill_r, 4, 4);
    }
    p.setPen(QColor("#ffd166"));
    p.drawText(QRectF(prog_r.right() + 10, panel_r.top() + 8, 62, 20),
        Qt::AlignVCenter | Qt::AlignRight, QString::number(static_cast<int>(m_reel_progress * 100)) + "%");

    // 判定条
    QRectF bar_r(k_reel_bar_x, k_reel_bar_y, k_reel_bar_w, k_reel_bar_h);
    draw_pill(p, bar_r, QColor(0, 0, 0, 130), QColor(140, 220, 255, 110), k_reel_bar_h / 2.0);

    double fp = fish_pos();
    bool in_zone = fabs(fp - m_zone_x) <= k_zone_half;
    double zx = bar_r.left() + m_zone_x * bar_r.width();
    double half = k_zone_half * bar_r.width();
    double z_left = max(bar_r.left() + 2.0, zx - half);
    double z_right = min(bar_r.right() - 2.0, zx + half);
    QRectF zone_r(z_left, bar_r.top() + 2, max(4.0, z_right - z_left), bar_r.height() - 4);

    // 罩住时给判定框加一层柔光
    if (in_zone)
    {
        p.setBrush(Qt::NoBrush);
        p.setPen(QPen(QColor(120, 255, 208, 70), 6.0));
        p.drawRoundedRect(zone_r, 10, 10);
    }
    p.setPen(QPen(in_zone ? QColor("#8dffd0") : QColor(120, 235, 190, 200), 2.0));
    p.setBrush(in_zone ? QColor(90, 240, 180, 95) : QColor(90, 240, 180, 55));
    p.drawRoundedRect(zone_r, 10, 10);

    // 小鱼标记（朝左逃跑的小鱼，尾巴在右）
    double fx = bar_r.left() + fp * bar_r.width();
    double fy = bar_r.center().y();
    p.save();
    p.translate(fx, fy);
    p.setPen(QPen(QColor(60, 36, 0), 1.2));
    p.setBrush(QColor("#ffb84d"));
    QPolygonF tail;
    tail << QPointF(9, 0) << QPointF(18, -6) << QPointF(18, 6);
    p.drawPolygon(tail);
    p.setBrush(QColor("#ffd166"));
    p.drawEllipse(QPointF(0, 0), 11.0, 7.0);
    p.setPen(Qt::NoPen);
    p.setBrush(QColor("#3a2400"));
    p.drawEllipse(QPointF(-5.0, -1.5), 1.7, 1.7);
    p.restore();
}

void fishing_scene::draw_hud(QPainter& p)
{
    // 左上：鱼塘名称
    QFont name_font(QStringLiteral("Microsoft YaHei UI"), 13, QFont::Bold);
    name_font.setPixelSize(18);
    QFontMetrics fm_name(name_font);
    QString name_q = QString::fromStdString(m_pond_name);
    double nw = fm_name.horizontalAdvance(name_q) + 54.0;
    QRectF name_r(16, 14, nw, 42);
    draw_pill(p, name_r, QColor(6, 20, 36, 165), QColor(140, 220, 255, 110), 21);
    p.setPen(Qt::NoPen);
    p.setBrush(QColor("#5fe3ff"));
    p.drawEllipse(QPointF(36.0, 35.0), 4.5, 4.5);
    p.setFont(name_font);
    p.setPen(QColor("#f4fbff"));
    p.drawText(name_r.adjusted(34, 0, -8, 0), Qt::AlignVCenter | Qt::AlignLeft, name_q);

    // 鱼塘描述（一行，超出省略，半透明底条上）
    QFont desc_font(QStringLiteral("Microsoft YaHei UI"));
    desc_font.setPixelSize(13);
    QFontMetrics fm_desc(desc_font);
    QString desc_q = fm_desc.elidedText(QString::fromStdString(m_pond_desc), Qt::ElideRight, 380);
    QRectF desc_r(16, 62, fm_desc.horizontalAdvance(desc_q) + 26.0, 26);
    draw_pill(p, desc_r, QColor(6, 20, 36, 120), QColor(140, 220, 255, 55), 13);
    p.setFont(desc_font);
    p.setPen(QColor(232, 246, 255, 235));
    p.drawText(desc_r, Qt::AlignCenter, desc_q);

    // 底部操作提示
    QString hint;
    bool hot = false;
    switch (m_phase)
    {
    case phase::ready: hint = QStringLiteral("按住 鼠标左键 / 空格 蓄力，松开抛竿"); break;
    case phase::charging: hint = QStringLiteral("松开抛竿！蓄力越久抛得越远"); hot = true; break;
    case phase::casting: hint = QStringLiteral("抛竿——"); break;
    case phase::waiting: hint = QStringLiteral("耐心等待鱼儿咬钩") + QString(static_cast<int>(m_time * 2.5) % 4, '.'); break;
    case phase::bite: hint = QStringLiteral("咬钩了！快点击 / 按空格 提竿！"); hot = true; break;
    case phase::reeling: hint = QStringLiteral("移动鼠标，让判定框罩住小鱼，把它拉上来！"); break;
    case phase::landing: hint = QStringLiteral("上鱼啦！"); hot = true; break;
    default: break;
    }
    if (!hint.isEmpty())
    {
        QFont hint_font(QStringLiteral("Microsoft YaHei UI"), 11, QFont::Bold);
        hint_font.setPixelSize(16);
        QFontMetrics fm_hint(hint_font);
        double hw = fm_hint.horizontalAdvance(hint) + 48.0;
        double hy = (m_phase == phase::reeling) ? 452.0 : 548.0;
        QRectF hint_r((k_win_w - hw) / 2.0, hy, hw, 38);
        QColor border = hot ? QColor(255, 209, 102, 205 + static_cast<int>(35 * sin(m_time * 8.0)))
            : QColor(140, 220, 255, 110);
        draw_pill(p, hint_r, QColor(6, 20, 36, 185), border, 19);
        p.setFont(hint_font);
        p.setPen(hot ? QColor("#ffd166") : QColor("#eaf6ff"));
        p.drawText(hint_r, Qt::AlignCenter, hint);
    }

    // 蓄力条（蓄力阶段）
    if (m_phase == phase::charging)
    {
        QRectF bar_r(270, 514, 260, 16);
        draw_pill(p, bar_r, QColor(0, 0, 0, 130), QColor(140, 220, 255, 120), 8);
        double fill_w = (bar_r.width() - 4) * m_power;
        if (fill_w > 0.5)
        {
            QRectF fill_r(bar_r.left() + 2, bar_r.top() + 2, fill_w, bar_r.height() - 4);
            QLinearGradient gr(bar_r.left(), 0, bar_r.right(), 0);
            gr.setColorAt(0.0, QColor("#4fe0ff"));
            gr.setColorAt(0.6, QColor("#ffd166"));
            gr.setColorAt(1.0, QColor("#ff7a5c"));
            p.setPen(Qt::NoPen);
            p.setBrush(gr);
            p.drawRoundedRect(fill_r, 6, 6);
        }
        double px = bar_r.left() + 2 + (bar_r.width() - 4) * m_power;
        p.setPen(QPen(QColor("#ffffff"), 1.6));
        p.drawLine(QPointF(px, bar_r.top() - 3), QPointF(px, bar_r.bottom() + 3));

        QFont tag_font(QStringLiteral("Microsoft YaHei UI"));
        tag_font.setPixelSize(12);
        p.setFont(tag_font);
        p.setPen(QColor(234, 246, 255, 215));
        p.drawText(QRectF(bar_r.left() - 62, bar_r.top() - 2, 54, 20), Qt::AlignRight | Qt::AlignVCenter, "力度");
        p.drawText(QRectF(bar_r.right() + 8, bar_r.top() - 2, 60, 20), Qt::AlignLeft | Qt::AlignVCenter,
            QString::number(static_cast<int>(m_power * 100)) + "%");
    }

    // 咬钩提示气泡
    if (m_phase == phase::bite)
    {
        QPointF b = bobber_pos();
        double bounce = fabs(sin(m_time * 9.0)) * 8.0;
        QPointF c(b.x(), b.y() - 66.0 - bounce);
        p.setBrush(Qt::NoBrush);
        double ring = 26.0 + 5.0 * sin(m_time * 12.0);
        p.setPen(QPen(QColor(255, 120, 100, 150), 2.0));
        p.drawEllipse(c, ring, ring);
        p.setPen(QPen(QColor(255, 90, 77, 220), 2.5));
        p.setBrush(QColor(255, 246, 214, 240));
        p.drawEllipse(c, 21.0, 21.0);
        p.setPen(Qt::NoPen);
        QPolygonF tri;
        tri << QPointF(c.x() - 6, c.y() + 18) << QPointF(c.x() + 6, c.y() + 18) << QPointF(c.x(), c.y() + 31);
        p.drawPolygon(tri);
        QFont ex_font(QStringLiteral("Microsoft YaHei UI"), 16, QFont::Bold);
        ex_font.setPixelSize(28);
        p.setFont(ex_font);
        p.setPen(QColor("#e5483c"));
        p.drawText(QRectF(c.x() - 21, c.y() - 22, 42, 42), Qt::AlignCenter, "!");
    }

    // 浮动提示（提竿太早 / 鱼跑掉等）
    if (!m_toast.isEmpty())
    {
        double remain = m_toast_life - m_toast_t;
        double alpha = remain < 0.45 ? remain / 0.45 : 1.0;
        if (alpha < 0.0) alpha = 0.0;
        QFont toast_font(QStringLiteral("Microsoft YaHei UI"), 13, QFont::Bold);
        toast_font.setPixelSize(19);
        QFontMetrics fm_toast(toast_font);
        double tw = fm_toast.horizontalAdvance(m_toast) + 56.0;
        QRectF tr((k_win_w - tw) / 2.0, 132, tw, 44);
        draw_pill(p, tr, QColor(6, 20, 36, static_cast<int>(205 * alpha)),
            QColor(255, 160, 120, static_cast<int>(190 * alpha)), 22);
        p.setFont(toast_font);
        p.setPen(QColor(255, 224, 170, static_cast<int>(255 * alpha)));
        p.drawText(tr, Qt::AlignCenter, m_toast);
    }
}

void fishing_scene::paintEvent(QPaintEvent*)
{
    QPainter p(this);
    p.setRenderHint(QPainter::Antialiasing);
    p.setRenderHint(QPainter::SmoothPixmapTransform);

    draw_bg(p);

    // 底部压暗，保证提示条清晰
    if (m_phase != phase::result && m_phase != phase::landing)
    {
        QLinearGradient g(0, k_win_h - 150, 0, k_win_h);
        g.setColorAt(0.0, QColor(0, 0, 0, 0));
        g.setColorAt(1.0, QColor(0, 0, 0, 120));
        p.fillRect(QRect(0, k_win_h - 150, k_win_w, 150), g);
    }

    // 蓄力时预览落点
    if (m_phase == phase::charging)
    {
        QPointF tgt = cast_target();
        double pulse = 0.5 + 0.5 * sin(m_time * 8.0);
        p.setBrush(Qt::NoBrush);
        p.setPen(QPen(QColor(255, 232, 150, 150 + static_cast<int>(70 * pulse)), 2.0));
        p.drawEllipse(QPointF(tgt.x(), tgt.y() + 2), 14 + 5 * pulse, 6 + 2 * pulse);
        p.setPen(QPen(QColor(255, 232, 150, 90), 1.5));
        p.drawEllipse(QPointF(tgt.x(), tgt.y() + 2), 26 + 6 * pulse, 11 + 2.5 * pulse);
        p.drawLine(QPointF(tgt.x() - 6, tgt.y() + 2), QPointF(tgt.x() + 6, tgt.y() + 2));
        p.drawLine(QPointF(tgt.x(), tgt.y() - 4), QPointF(tgt.x(), tgt.y() + 8));
    }

    draw_water_fx(p);
    draw_line_and_bobber(p);
    draw_rod(p);
    draw_catch_fx(p);
    draw_hud(p);
    if (m_phase == phase::reeling) draw_reel_panel(p);

    // 结算时盖一层半透明遮罩，突出卡片
    if (m_phase == phase::result)
    {
        p.fillRect(rect(), QColor(3, 10, 20, 150));
    }
}

void open_fishing_scene(int pond_id, const string& user)
{
    fishing_scene* fsw = new fishing_scene(pond_id, user);
    fsw->show();
}
