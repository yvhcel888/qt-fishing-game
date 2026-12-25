
#include"ui.h"
#include"theme.h"
#include<QFrame>

using namespace std;

class aurora_widget : public QWidget
{
public:
    enum class aurora_theme {
        pastel_aurora,   // 浅色极光（适合登录/注册卡片）
        deep_sea_neon     // 深海霓虹极光（适合钓鱼游戏主界面，更炫酷）
    };

    explicit aurora_widget(QWidget* parent = nullptr, aurora_theme theme = aurora_theme::deep_sea_neon)
        : QWidget(parent), m_theme(theme)
    {
        setMouseTracking(true);
        init_particles(36);

        timer = new QTimer(this);
        QObject::connect(timer, &QTimer::timeout, this, [this]() {
            phase += 0.022;
            // 鼠标视差平滑插值
            m_parallax_x += (m_target_parallax_x - m_parallax_x) * 0.08;
            m_parallax_y += (m_target_parallax_y - m_parallax_y) * 0.08;
            update();
            });
        timer->start(16); // ~60fps；若核显卡顿可改 33
    }

    ~aurora_widget() override
    {
        stop_animation();
    }

    void stop_animation()
    {
        if (timer && timer->isActive()) {
            timer->stop();
        }
    }

    void set_theme(aurora_theme theme)
    {
        m_theme = theme;
        update();
    }

protected:
    void mouseMoveEvent(QMouseEvent* event) override
    {
        if (width() > 0 && height() > 0) {
            const double nx = (event->position().x() / width()) * 2.0 - 1.0;  // [-1, 1]
            const double ny = (event->position().y() / height()) * 2.0 - 1.0; // [-1, 1]
            m_target_parallax_x = nx * 28.0;
            m_target_parallax_y = ny * 18.0;
        }
        QWidget::mouseMoveEvent(event);
    }

    void leaveEvent(QEvent* event) override
    {
        m_target_parallax_x = 0.0;
        m_target_parallax_y = 0.0;
        QWidget::leaveEvent(event);
    }

    void paintEvent(QPaintEvent*) override
    {
        QPainter p(this);
        p.setRenderHint(QPainter::Antialiasing);

        const double w = width();
        const double h = height();
        const double t = phase;

        // 1. 底色渐变
        QLinearGradient bg(0, 0, w, h);
        if (m_theme == aurora_theme::deep_sea_neon) {
            bg.setColorAt(0.0, QColor("#060b19"));
            bg.setColorAt(0.55, QColor("#0d1b36"));
            bg.setColorAt(1.0, QColor("#1b0f2e"));
        }
        else {
            bg.setColorAt(0.0, QColor("#e8f1ff"));
            bg.setColorAt(0.5, QColor("#efe6ff"));
            bg.setColorAt(1.0, QColor("#ffe6f4"));
        }
        p.fillRect(rect(), bg);

        // 2. 柔光团（带鼠标视差）
        p.setCompositionMode(QPainter::CompositionMode_SourceOver);
        auto draw_blob = [&](double cx, double cy, double r, const QColor& base, int alpha) {
            QRadialGradient g(QPointF(cx, cy), r);
            QColor c = base;
            c.setAlpha(alpha);
            g.setColorAt(0.0, c);
            c.setAlpha(static_cast<int>(alpha * 0.55));
            g.setColorAt(0.45, c);
            c.setAlpha(static_cast<int>(alpha * 0.18));
            g.setColorAt(0.78, c);
            c.setAlpha(0);
            g.setColorAt(1.0, c);

            p.setPen(Qt::NoPen);
            p.setBrush(g);
            p.drawEllipse(QPointF(cx, cy), r, r);
            };

        const double blob_radius = max(w, h) * 0.62;
        const double px = m_parallax_x;
        const double py = m_parallax_y;

        if (m_theme == aurora_theme::deep_sea_neon) {
            draw_blob(w * 0.22 + px * 0.8 + w * 0.10 * std::sin(t * 0.7),
                h * 0.28 + py * 0.8 + h * 0.08 * std::cos(t * 0.9),
                blob_radius, QColor(0, 229, 255), 115);     // 赛博青
            draw_blob(w * 0.78 + px * 1.1 + w * 0.09 * std::cos(t * 0.6 + 1.2),
                h * 0.32 + py * 1.1 + h * 0.10 * std::sin(t * 0.8 + 0.5),
                blob_radius, QColor(138, 43, 226), 125);    // 极光紫
            draw_blob(w * 0.52 + px * 0.6 + w * 0.14 * std::sin(t * 0.5 + 2.0),
                h * 0.82 + py * 0.6 + h * 0.07 * std::cos(t * 0.7),
                blob_radius * 0.9, QColor(255, 64, 160), 95); // 霓虹粉
        }
        else {
            draw_blob(w * 0.20 + px * 0.7 + w * 0.12 * std::sin(t * 0.7),
                h * 0.25 + py * 0.7 + h * 0.10 * std::cos(t * 0.9),
                blob_radius, QColor(0, 170, 255), 165);
            draw_blob(w * 0.80 + px * 0.9 + w * 0.10 * std::cos(t * 0.6 + 1.2),
                h * 0.30 + py * 0.9 + h * 0.12 * std::sin(t * 0.8 + 0.5),
                blob_radius, QColor(140, 70, 255), 165);
            draw_blob(w * 0.45 + px * 0.5 + w * 0.18 * std::sin(t * 0.5 + 2.0),
                h * 0.85 + py * 0.5 + h * 0.08 * std::cos(t * 0.7),
                blob_radius, QColor(255, 50, 170), 145);
        }

        // 3. 流动极光丝带（用 Additive 提亮，深色背景下最出彩）
        p.setCompositionMode(m_theme == aurora_theme::deep_sea_neon
            ? QPainter::CompositionMode_Plus
            : QPainter::CompositionMode_SourceOver);
        draw_ribbon(p, w, h, t * 0.85, h * 0.34, h * 0.11,
            QColor(0, 255, 210, m_theme == aurora_theme::deep_sea_neon ? 68 : 32),
            QColor(80, 140, 255, 0));
        draw_ribbon(p, w, h, t * 0.62 + 1.7, h * 0.56, h * 0.14,
            QColor(185, 85, 255, m_theme == aurora_theme::deep_sea_neon ? 56 : 26),
            QColor(255, 90, 190, 0));

        // 4. 浮动微光粒子/水波光点
        p.setCompositionMode(QPainter::CompositionMode_SourceOver);
        for (const auto& pt : m_particles) {
            double x = pt.nx * w + px * pt.depth + std::sin(t * pt.speed + pt.phase) * 14.0;
            double y = pt.ny * h + py * pt.depth + std::cos(t * pt.speed * 0.8 + pt.phase) * 10.0;
            double alpha_pulse = 0.45 + 0.55 * std::sin(t * 2.2 + pt.phase);
            int a = static_cast<int>(pt.base_alpha * alpha_pulse);

            QColor dot_color = (m_theme == aurora_theme::deep_sea_neon)
                ? QColor(180, 248, 255, a)
                : QColor(255, 255, 255, a);
            p.setPen(Qt::NoPen);
            p.setBrush(dot_color);
            p.drawEllipse(QPointF(x, y), pt.radius, pt.radius);
        }

        // 5. 微妙暗角，突出前景卡片/文字
        if (m_theme == aurora_theme::deep_sea_neon) {
            QRadialGradient vignette(QPointF(w * 0.5, h * 0.5), max(w, h) * 0.75);
            vignette.setColorAt(0.0, QColor(0, 0, 0, 0));
            vignette.setColorAt(1.0, QColor(0, 0, 0, 120));
            p.fillRect(rect(), vignette);
        }
    }

private:
    struct particle {
        double nx = 0.0;
        double ny = 0.0;
        double radius = 1.5;
        double depth = 0.5;
        double speed = 1.0;
        double phase = 0.0;
        int base_alpha = 120;
    };

    void init_particles(int count)
    {
        std::mt19937 rng(42);
        std::uniform_real_distribution<double> u01(0.0, 1.0);
        std::uniform_real_distribution<double> ur(1.0, 3.2);
        std::uniform_real_distribution<double> ud(0.2, 1.4);
        std::uniform_real_distribution<double> us(0.4, 1.3);
        std::uniform_int_distribution<int> ua(55, 175);

        m_particles.clear();
        m_particles.reserve(count);
        for (int i = 0; i < count; ++i) {
            m_particles.push_back({ u01(rng), u01(rng), ur(rng), ud(rng),
                                   us(rng), u01(rng) * 6.28318, ua(rng) });
        }
    }

    void draw_ribbon(QPainter& p, double w, double h, double t,
        double base_y, double amp, const QColor& top_color, const QColor& bottom_color)
    {
        const int steps = 48;
        const double thickness = h * 0.22;
        QPainterPath path;

        for (int i = 0; i <= steps; ++i) {
            double u = static_cast<double>(i) / steps;
            double x = u * w + m_parallax_x * 0.9;
            double y = base_y
                + std::sin(u * 5.2 + t) * amp
                + std::cos(u * 2.5 - t * 0.7) * (amp * 0.45);
            if (i == 0) path.moveTo(x, y);
            else path.lineTo(x, y);
        }
        for (int i = steps; i >= 0; --i) {
            double u = static_cast<double>(i) / steps;
            double x = u * w + m_parallax_x * 0.9;
            double y = base_y + thickness
                + std::sin(u * 4.4 + t + 1.1) * (amp * 0.85)
                + std::cos(u * 2.1 - t * 0.5) * (amp * 0.35);
            path.lineTo(x, y);
        }
        path.closeSubpath();

        QLinearGradient grad(0, base_y - amp, 0, base_y + thickness + amp);
        grad.setColorAt(0.0, QColor(top_color.red(), top_color.green(), top_color.blue(), 0));
        grad.setColorAt(0.35, top_color);
        grad.setColorAt(1.0, bottom_color);

        p.setPen(Qt::NoPen);
        p.setBrush(grad);
        p.drawPath(path);
    }

    QTimer* timer = nullptr;
    aurora_theme m_theme = aurora_theme::deep_sea_neon;
    double phase = 0.0;
    double m_parallax_x = 0.0;
    double m_parallax_y = 0.0;
    double m_target_parallax_x = 0.0;
    double m_target_parallax_y = 0.0;
    std::vector<particle> m_particles;
};

MYSQL* conn = connect();

int create_ui(int argc, char* argv[])
{
    QApplication app(argc, argv);
    apply_ui_style(app);

    // 登录界面
    QLabel* lg_title_l = new QLabel("基于Qt与MySQL的\n钓鱼养成游戏设计与实现");
    lg_title_l->setObjectName("heroTitle");
    lg_title_l->setStyleSheet("font-size:26px;");
    lg_title_l->setAlignment(Qt::AlignCenter);
    QLabel* lg_sub_l = new QLabel("FISHING  ·  AQUARIUM");
    lg_sub_l->setObjectName("heroSub");
    lg_sub_l->setAlignment(Qt::AlignCenter);

    QLabel* id_l = new QLabel("账号");
    QLabel* pswd_l = new QLabel("密码");
    QLineEdit* id_le = new QLineEdit;
    QLineEdit* pswd_le = new QLineEdit;
    QPushButton* lg_pb = new QPushButton("登录");
    QPushButton* cpb = new QPushButton("修改密码");
    lg_pb->setFixedSize(150, 40);
    cpb->setFixedSize(150, 40);
    lg_pb->setObjectName("primaryBtn");
    cpb->setObjectName("ghostBtn");
    lg_pb->setCursor(Qt::PointingHandCursor);
    cpb->setCursor(Qt::PointingHandCursor);
    id_le->setPlaceholderText("请输入账号");
    pswd_le->setPlaceholderText("请输入密码");
    id_le->setFixedHeight(40);
    pswd_le->setFixedHeight(40);

    QHBoxLayout* id_hbl = new QHBoxLayout;
    id_l->setFixedWidth(64);
    id_hbl->addWidget(id_l);
    id_hbl->addWidget(id_le, 1);

    QHBoxLayout* pswd_hbl = new QHBoxLayout;
    pswd_l->setFixedWidth(64);
    pswd_hbl->addWidget(pswd_l);
    pswd_hbl->addWidget(pswd_le, 1);
    pswd_le->setEchoMode(QLineEdit::Password);

    QHBoxLayout* bhbl = new QHBoxLayout;
    bhbl->setSpacing(14);
    bhbl->addStretch();
    bhbl->addWidget(lg_pb);
    bhbl->addWidget(cpb);
    bhbl->addStretch();

    QVBoxLayout* lg_main_vbl = new QVBoxLayout;
    lg_main_vbl->setContentsMargins(38, 30, 38, 30);
    lg_main_vbl->setSpacing(14);
    lg_main_vbl->addWidget(lg_title_l);
    lg_main_vbl->addWidget(lg_sub_l);
    lg_main_vbl->addSpacing(10);
    lg_main_vbl->addLayout(id_hbl);
    lg_main_vbl->addLayout(pswd_hbl);
    lg_main_vbl->addSpacing(6);
    lg_main_vbl->addLayout(bhbl);

    QFrame* lg_card = new QFrame;
    lg_card->setObjectName("glassCard");
    lg_card->setFixedWidth(430);
    lg_card->setLayout(lg_main_vbl);

    QWidget* lg_w = new QWidget;
    QVBoxLayout* lg_page_vbl = new QVBoxLayout;
    lg_page_vbl->setContentsMargins(20, 10, 20, 20);
    lg_page_vbl->addStretch();
    lg_page_vbl->addWidget(lg_card, 0, Qt::AlignHCenter);
    lg_page_vbl->addStretch();
    lg_w->setLayout(lg_page_vbl);

    // 注册界面
    QLabel* rg_title_l = new QLabel("创建账号");
    rg_title_l->setAlignment(Qt::AlignCenter);
    rg_title_l->setStyleSheet("font-size:28px; font-weight:800; color:#f4fbff;");
    QLabel* rg_sub_l = new QLabel("注册新玩家，开启你的垂钓与养鱼之旅");
    rg_sub_l->setObjectName("heroSub");
    rg_sub_l->setAlignment(Qt::AlignCenter);

    QLabel* rg_id_l = new QLabel("账号");
    QLabel* rg_pswd_l = new QLabel("密码");
    QLabel* rg_cfm_pswd_l = new QLabel("确认密码");
    QLineEdit* rg_id_le = new QLineEdit;
    QLineEdit* rg_pswd_le = new QLineEdit;
    QLineEdit* rg_cfm_pswd_le = new QLineEdit;
    QPushButton* rg_pb = new QPushButton("注册");
    rg_pb->setFixedSize(150, 40);
    rg_pb->setObjectName("primaryBtn");
    rg_pb->setCursor(Qt::PointingHandCursor);
    rg_id_le->setPlaceholderText("请输入账号");
    rg_pswd_le->setPlaceholderText("请输入密码");
    rg_cfm_pswd_le->setPlaceholderText("请再次输入密码");
    rg_id_le->setFixedHeight(40);
    rg_pswd_le->setFixedHeight(40);
    rg_cfm_pswd_le->setFixedHeight(40);

    QHBoxLayout* rg_id_hbl = new QHBoxLayout;
    rg_id_l->setFixedWidth(64);
    rg_id_hbl->addWidget(rg_id_l);
    rg_id_hbl->addWidget(rg_id_le, 1);

    QHBoxLayout* rg_pswd_hbl = new QHBoxLayout;
    rg_pswd_l->setFixedWidth(64);
    rg_pswd_hbl->addWidget(rg_pswd_l);
    rg_pswd_hbl->addWidget(rg_pswd_le, 1);
    rg_pswd_le->setEchoMode(QLineEdit::Password);

    QHBoxLayout* rg_cfm_pswd_hbl = new QHBoxLayout;
    rg_cfm_pswd_l->setFixedWidth(64);
    rg_cfm_pswd_hbl->addWidget(rg_cfm_pswd_l);
    rg_cfm_pswd_hbl->addWidget(rg_cfm_pswd_le, 1);
    rg_cfm_pswd_le->setEchoMode(QLineEdit::Password);

    QHBoxLayout* rg_bhbl = new QHBoxLayout;
    rg_bhbl->addStretch();
    rg_bhbl->addWidget(rg_pb);
    rg_bhbl->addStretch();

    QVBoxLayout* rg_main_vbl = new QVBoxLayout;
    rg_main_vbl->setContentsMargins(38, 28, 38, 30);
    rg_main_vbl->setSpacing(14);
    rg_main_vbl->addWidget(rg_title_l);
    rg_main_vbl->addWidget(rg_sub_l);
    rg_main_vbl->addSpacing(8);
    rg_main_vbl->addLayout(rg_id_hbl);
    rg_main_vbl->addLayout(rg_pswd_hbl);
    rg_main_vbl->addLayout(rg_cfm_pswd_hbl);
    rg_main_vbl->addSpacing(6);
    rg_main_vbl->addLayout(rg_bhbl);

    QFrame* rg_card = new QFrame;
    rg_card->setObjectName("glassCard");
    rg_card->setFixedWidth(430);
    rg_card->setLayout(rg_main_vbl);

    QWidget* rg_w = new QWidget;
    QVBoxLayout* rg_page_vbl = new QVBoxLayout;
    rg_page_vbl->setContentsMargins(20, 10, 20, 20);
    rg_page_vbl->addStretch();
    rg_page_vbl->addWidget(rg_card, 0, Qt::AlignHCenter);
    rg_page_vbl->addStretch();
    rg_w->setLayout(rg_page_vbl);

    // 顶部登录注册切换按钮
    QPushButton* lg_tg_pb = new QPushButton("登录");
    QPushButton* rg_tg_pb = new QPushButton("注册");
    lg_tg_pb->setFixedSize(120, 36);
    rg_tg_pb->setFixedSize(120, 36);
    lg_tg_pb->setCheckable(true);
    rg_tg_pb->setCheckable(true);
    lg_tg_pb->setChecked(true);
    lg_tg_pb->setObjectName("tabBtn");
    rg_tg_pb->setObjectName("tabBtn");
    lg_tg_pb->setCursor(Qt::PointingHandCursor);
    rg_tg_pb->setCursor(Qt::PointingHandCursor);

    QHBoxLayout* tg_hbl = new QHBoxLayout;
    tg_hbl->setSpacing(12);
    tg_hbl->addStretch();
    tg_hbl->addWidget(lg_tg_pb);
    tg_hbl->addWidget(rg_tg_pb);
    tg_hbl->addStretch();

    // 登录注册页面堆栈
    QStackedWidget* stk_w = new QStackedWidget;
    stk_w->addWidget(lg_w);
    stk_w->addWidget(rg_w);
    stk_w->setCurrentIndex(0);

    // 总窗口
    QVBoxLayout* main_vbl = new QVBoxLayout;
    main_vbl->setContentsMargins(24, 20, 24, 24);
    main_vbl->setSpacing(8);
    main_vbl->addLayout(tg_hbl);
    main_vbl->addWidget(stk_w, 1);

    aurora_widget* main_w = new aurora_widget;
    main_w->setLayout(main_vbl);
    main_w->setWindowTitle("基于Qt与MySQL的钓鱼养成游戏设计与实现");
    main_w->setAttribute(Qt::WA_DeleteOnClose);
    main_w->resize(880, 620);
    main_w->show();

    // 顶部切换页面
    QObject::connect(lg_tg_pb, &QPushButton::clicked, main_w, [=]() {
        stk_w->setCurrentIndex(0);
        lg_tg_pb->setChecked(true);
        rg_tg_pb->setChecked(false);
        });

    QObject::connect(rg_tg_pb, &QPushButton::clicked, main_w, [=]() {
        stk_w->setCurrentIndex(1);
        lg_tg_pb->setChecked(false);
        rg_tg_pb->setChecked(true);
        });

    // 回车快捷提交
    QObject::connect(id_le, &QLineEdit::returnPressed, lg_pb, &QPushButton::click);
    QObject::connect(pswd_le, &QLineEdit::returnPressed, lg_pb, &QPushButton::click);
    QObject::connect(rg_cfm_pswd_le, &QLineEdit::returnPressed, rg_pb, &QPushButton::click);

    // 1. 登录事件：成功后先显示游戏主界面，再销毁 main_w
    QObject::connect(lg_pb, &QPushButton::clicked, main_w, [=]() {
        const string user = id_le->text().trimmed().toStdString();
        const string pwd = pswd_le->text().toStdString();

        if (user.empty() || pwd.empty()) {
            QMessageBox::warning(main_w, "提示", "账号和密码不能为空");
            return;
        }

        int ret = select_account(conn, user, pwd);
        if (ret == 2) {
            QMessageBox::information(main_w, "成功", "登录成功");
            create_start(user);
            main_w->close();
        }
        else if (ret == 1) {
            QMessageBox::warning(main_w, "失败", "密码错误");
        }
        else if (ret == 0) {
            QMessageBox::warning(main_w, "失败", "账号不存在");
        }
        else {
            QMessageBox::critical(main_w, "错误", "数据库查询失败");
        }
        });
    // 2. 注册提交事件
    QObject::connect(rg_pb, &QPushButton::clicked, main_w, [=]() {
        const string user = rg_id_le->text().trimmed().toStdString();
        const string pwd = rg_pswd_le->text().toStdString();
        const string cfm = rg_cfm_pswd_le->text().toStdString();

        if (user.empty() || pwd.empty()) {
            QMessageBox::warning(main_w, "提示", "账号和密码不能为空");
            return;
        }
        if (pwd != cfm) {
            QMessageBox::warning(main_w, "提示", "两次输入的密码不一致");
            return;
        }

        if (insert_account(conn, user, md5(pwd))) {
            QMessageBox::information(main_w, "成功", "注册成功，请切换到登录页");
            stk_w->setCurrentIndex(0);
            lg_tg_pb->setChecked(true);
            rg_tg_pb->setChecked(false);
            rg_id_le->clear();
            rg_pswd_le->clear();
            rg_cfm_pswd_le->clear();
        }
        else {
            QMessageBox::warning(main_w, "失败", "注册失败（可能账号已存在）");
        }
        });

    // 3. 修改密码事件
    QObject::connect(cpb, &QPushButton::clicked, main_w, [=]() {
        bool ok = false;
        QString q_user = QInputDialog::getText(main_w, "修改密码", "账号：", QLineEdit::Normal, id_le->text(), &ok);
        if (!ok || q_user.trimmed().isEmpty()) return;

        QString q_old = QInputDialog::getText(main_w, "修改密码", "原密码：", QLineEdit::Password, "", &ok);
        if (!ok || q_old.isEmpty()) return;

        QString q_new = QInputDialog::getText(main_w, "修改密码", "新密码：", QLineEdit::Password, "", &ok);
        if (!ok || q_new.isEmpty()) return;

        int ret = update_password(conn, q_user.trimmed().toStdString(),
            q_old.toStdString(), q_new.toStdString());
        if (ret == 1) {
            QMessageBox::information(main_w, "成功", "密码修改成功");
        }
        else if (ret == 0) {
            QMessageBox::warning(main_w, "失败", "账号不存在或原密码错误");
        }
        else {
            QMessageBox::critical(main_w, "错误", "数据库更新失败");
        }
        });

    return app.exec();
}
