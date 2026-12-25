#define WIN32_LEAN_AND_MEAN
#define NOMINMAX
#include <windows.h>
#include <mmsystem.h>
#pragma comment(lib, "winmm.lib")

#include "theme.h"
#include <QDir>
#include <QFile>
#include <QCoreApplication>
#include <QFont>
#include <QPainter>
#include <QPainterPath>
#include <QLinearGradient>
#include <QRadialGradient>
#include <QIcon>
#include <random>
#include <cmath>
using namespace std;

QString asset_path(const QString& rel)
{
    QString r = rel;
    r.replace('\\', '/');
    if (QFile::exists(r)) return r;

    QStringList roots;
    roots << QDir::currentPath();
    QDir d(QCoreApplication::applicationDirPath());
    for (int i = 0; i < 5; ++i)
    {
        roots << d.absolutePath();
        if (!d.cdUp()) break;
    }
    for (const QString& root : roots)
    {
        QString p = root + "/" + r;
        if (QFile::exists(p)) return p;
    }
    return r;
}

void play_sound(const QString& name)
{
    if (name.isEmpty())
    {
        PlaySoundW(nullptr, nullptr, 0);
        return;
    }
    // 设置环境变量 FG_MUTE=1 可静音（测试/演示用）
    if (qEnvironmentVariableIsSet("FG_MUTE")) return;
    const QString p = asset_path("assets/selected/sfx/" + name);
    PlaySoundW(reinterpret_cast<LPCWSTR>(p.utf16()), nullptr,
        SND_FILENAME | SND_ASYNC | SND_NODEFAULT);
}

QPixmap cover_pixmap(const QString& path, int w, int h)
{
    QPixmap src(path);
    if (src.isNull()) return src;
    QPixmap scaled = src.scaled(w, h, Qt::KeepAspectRatioByExpanding, Qt::SmoothTransformation);
    QPixmap out(w, h);
    out.fill(Qt::transparent);
    QPainter p(&out);
    p.setRenderHint(QPainter::Antialiasing);
    QPainterPath clip;
    clip.addRoundedRect(QRectF(0, 0, w, h), 10, 10);
    p.setClipPath(clip);
    p.drawPixmap((w - scaled.width()) / 2, (h - scaled.height()) / 2, scaled);
    return out;
}

void apply_ui_style(QApplication& app)
{
    app.setStyle("Fusion");
    QFont font(QStringLiteral("Microsoft YaHei UI"), 10);
    app.setFont(font);
    app.setWindowIcon(QIcon(asset_path("assets/selected/fish/creatures/koi-chibi.png")));

    const char* qss = R"QSS(
* { font-family: "Microsoft YaHei UI", "Microsoft YaHei", sans-serif; }
QLabel { color: #eaf6ff; background: transparent; }
QToolTip { background: #0c2136; color: #eaf6ff; border: 1px solid #3fa9d6; padding: 4px 8px; }

QLabel#heroTitle { font-size: 40px; font-weight: 800; color: #f4fbff; }
QLabel#heroSub { font-size: 13px; color: #9fd8ef; }
QLabel#pageTitle { font-size: 26px; font-weight: 800; color: #f4fbff; }
QLabel#subText { font-size: 13px; color: #9fc6dd; }
QLabel#coinLabel {
    background: rgba(255, 209, 102, 0.14);
    color: #ffd166;
    border: 1px solid rgba(255, 209, 102, 0.55);
    border-radius: 15px;
    padding: 6px 16px;
    font-size: 14px;
    font-weight: 700;
}
QLabel#chipLabel {
    background: rgba(8, 26, 46, 0.66);
    color: #d7f3ff;
    border: 1px solid rgba(120, 210, 245, 0.35);
    border-radius: 15px;
    padding: 6px 16px;
    font-size: 14px;
    font-weight: 600;
}

QPushButton {
    background: qlineargradient(x1:0, y1:0, x2:0, y2:1, stop:0 #23b3dc, stop:1 #1273b5);
    color: #ffffff;
    border: 1px solid rgba(150, 235, 255, 0.55);
    border-radius: 10px;
    padding: 8px 20px;
    font-size: 14px;
    font-weight: 600;
}
QPushButton:hover {
    background: qlineargradient(x1:0, y1:0, x2:0, y2:1, stop:0 #3fd0f2, stop:1 #1a8bd0);
    border: 1px solid #b6f6ff;
}
QPushButton:pressed { background: #0e5f99; }
QPushButton:disabled {
    background: rgba(80, 100, 120, 0.35);
    color: rgba(220, 235, 245, 0.45);
    border: 1px solid rgba(150, 180, 200, 0.25);
}
QPushButton#primaryBtn {
    background: qlineargradient(x1:0, y1:0, x2:0, y2:1, stop:0 #ffe08a, stop:1 #f0a232);
    color: #3a2400;
    border: 1px solid #ffe9b0;
}
QPushButton#primaryBtn:hover {
    background: qlineargradient(x1:0, y1:0, x2:0, y2:1, stop:0 #fff0b8, stop:1 #ffb84d);
    border: 1px solid #ffffff;
}
QPushButton#primaryBtn:pressed { background: #d98c1f; }
QPushButton#ghostBtn {
    background: rgba(10, 30, 52, 0.55);
    color: #cfefff;
    border: 1px solid rgba(120, 210, 245, 0.45);
}
QPushButton#ghostBtn:hover { background: rgba(24, 62, 98, 0.85); border: 1px solid #8fe9ff; }
QPushButton#smallBtn { padding: 4px 12px; font-size: 12px; font-weight: 600; border-radius: 8px; }
QPushButton#smallGhostBtn {
    background: rgba(10, 30, 52, 0.55);
    color: #cfefff;
    border: 1px solid rgba(120, 210, 245, 0.45);
    padding: 4px 12px;
    font-size: 12px;
    font-weight: 500;
    border-radius: 8px;
}
QPushButton#smallGhostBtn:hover { background: rgba(24, 62, 98, 0.85); border: 1px solid #8fe9ff; }
QPushButton#smallGoldBtn {
    background: qlineargradient(x1:0, y1:0, x2:0, y2:1, stop:0 #ffe08a, stop:1 #f0a232);
    color: #3a2400;
    border: 1px solid #ffe9b0;
    padding: 4px 12px;
    font-size: 12px;
    font-weight: 700;
    border-radius: 8px;
}
QPushButton#smallGoldBtn:hover { background: #ffd166; }
QPushButton#tabBtn {
    background: rgba(8, 24, 42, 0.55);
    color: #9fc6dd;
    border: 1px solid rgba(120, 200, 235, 0.28);
    border-radius: 18px;
    padding: 6px 26px;
    font-weight: 500;
}
QPushButton#tabBtn:hover { color: #eaf6ff; border: 1px solid rgba(140, 230, 255, 0.65); }
QPushButton#tabBtn:checked {
    background: qlineargradient(x1:0, y1:0, x2:0, y2:1, stop:0 #27b9e0, stop:1 #1479b8);
    color: #ffffff;
    border: 1px solid #aef5ff;
    font-weight: 700;
}
QPushButton#menuBtn {
    background: qlineargradient(x1:0, y1:0, x2:1, y2:0, stop:0 rgba(12, 42, 70, 0.88), stop:1 rgba(16, 70, 104, 0.88));
    border: 1px solid rgba(130, 220, 255, 0.45);
    border-radius: 16px;
    padding: 0px 26px;
    font-size: 20px;
    font-weight: 700;
    color: #f2fbff;
    text-align: left;
}
QPushButton#menuBtn:hover {
    background: qlineargradient(x1:0, y1:0, x2:1, y2:0, stop:0 rgba(24, 86, 130, 0.95), stop:1 rgba(28, 120, 168, 0.95));
    border: 1px solid #ffd166;
}

QLineEdit {
    background: rgba(6, 20, 36, 0.78);
    border: 1px solid rgba(110, 200, 240, 0.35);
    border-radius: 10px;
    padding: 8px 12px;
    color: #eaf6ff;
    font-size: 14px;
    min-height: 22px;
    selection-background-color: #1e88c7;
}
QLineEdit:focus { border: 1px solid #5fe3ff; background: rgba(8, 28, 50, 0.92); }

QScrollArea { background: transparent; border: none; }
QWidget#scrollViewport, QWidget#listCanvas { background: transparent; }
QScrollBar:vertical { background: transparent; width: 10px; margin: 2px; }
QScrollBar::handle:vertical { background: rgba(110, 200, 240, 0.45); border-radius: 4px; min-height: 30px; }
QScrollBar::handle:vertical:hover { background: rgba(140, 230, 255, 0.75); }
QScrollBar::add-line:vertical, QScrollBar::sub-line:vertical { height: 0px; }
QScrollBar::add-page:vertical, QScrollBar::sub-page:vertical { background: transparent; }

QMessageBox, QInputDialog, QDialog { background-color: #0b2036; }
QMessageBox QLabel, QInputDialog QLabel { color: #eaf6ff; font-size: 14px; }
QMessageBox QPushButton, QInputDialog QPushButton { min-width: 76px; }

QFrame#glassCard {
    background: rgba(7, 22, 40, 0.78);
    border: 1px solid rgba(120, 215, 255, 0.38);
    border-radius: 18px;
}
QFrame#fishRow, QFrame#rodCard {
    background: rgba(12, 36, 60, 0.72);
    border: 1px solid rgba(110, 190, 230, 0.22);
    border-radius: 12px;
}
QFrame#fishRow:hover, QFrame#rodCard:hover {
    border: 1px solid rgba(140, 235, 255, 0.55);
    background: rgba(18, 50, 80, 0.82);
}
QFrame#pondCard {
    background: rgba(8, 24, 42, 0.72);
    border: 1px solid rgba(120, 215, 255, 0.28);
    border-radius: 16px;
}
QFrame#pondCard:hover { border: 1px solid rgba(140, 235, 255, 0.8); }
QFrame#pondCard[selected="true"] {
    background: rgba(16, 46, 74, 0.92);
    border: 2px solid #ffd166;
}
QFrame#resultCard {
    background: rgba(7, 22, 40, 0.95);
    border: 1px solid rgba(255, 209, 102, 0.6);
    border-radius: 20px;
}
)QSS";
    app.setStyleSheet(QString::fromUtf8(qss));
}

bg_widget::bg_widget(const QString& bg_rel, QWidget* parent, bool bubbles)
    : QWidget(parent)
{
    if (!bg_rel.isEmpty())
    {
        m_bg = QPixmap(asset_path(bg_rel));
    }

    if (bubbles)
    {
        mt19937 rng(20261221);
        uniform_real_distribution<double> u01(0.0, 1.0);
        for (int i = 0; i < 26; ++i)
        {
            bubble b;
            b.nx = u01(rng);
            b.ny = u01(rng);
            b.r = 1.6 + u01(rng) * 3.6;
            b.speed = 0.012 + u01(rng) * 0.03;
            b.phase = u01(rng) * 6.28318;
            b.depth = 0.5 + u01(rng);
            m_bubbles.push_back(b);
        }
    }

    timer = new QTimer(this);
    QObject::connect(timer, &QTimer::timeout, this, [this]() {
        phase += 0.033;
        update();
        });
    timer->start(33);
}

void bg_widget::resizeEvent(QResizeEvent* event)
{
    QWidget::resizeEvent(event);
    m_scaled_for = QSize();
}

void bg_widget::paintEvent(QPaintEvent*)
{
    QPainter p(this);
    p.setRenderHint(QPainter::Antialiasing);
    const double w = width();
    const double h = height();
    const double t = phase;

    if (!m_bg.isNull())
    {
        // 背景图铺满窗口（居中裁切），尺寸不变时复用缩放结果
        if (m_scaled.isNull() || m_scaled_for != size())
        {
            m_scaled = m_bg.scaled(size(), Qt::KeepAspectRatioByExpanding, Qt::SmoothTransformation);
            m_scaled_for = size();
        }
        p.drawPixmap((w - m_scaled.width()) / 2.0, (h - m_scaled.height()) / 2.0, m_scaled);

        // 压暗背景，突出前景控件
        QLinearGradient shade(0, 0, 0, h);
        shade.setColorAt(0.0, QColor(4, 12, 24, 92));
        shade.setColorAt(0.45, QColor(4, 14, 28, 42));
        shade.setColorAt(1.0, QColor(3, 10, 22, 155));
        p.fillRect(rect(), shade);
    }
    else
    {
        // 深海底色
        QLinearGradient bg(0, 0, 0, h);
        bg.setColorAt(0.0, QColor("#061529"));
        bg.setColorAt(0.55, QColor("#0b2743"));
        bg.setColorAt(1.0, QColor("#0e3350"));
        p.fillRect(rect(), bg);

        // 两团缓慢漂移的柔光
        QRadialGradient g1(QPointF(w * 0.18 + sin(t * 0.6) * 30.0, h * 0.2), w * 0.55);
        g1.setColorAt(0.0, QColor(0, 200, 255, 46));
        g1.setColorAt(1.0, QColor(0, 200, 255, 0));
        p.fillRect(rect(), g1);
        QRadialGradient g2(QPointF(w * 0.85, h * 0.78 + cos(t * 0.5) * 20.0), w * 0.6);
        g2.setColorAt(0.0, QColor(80, 90, 255, 52));
        g2.setColorAt(1.0, QColor(80, 90, 255, 0));
        p.fillRect(rect(), g2);
    }

    // 漂浮气泡 / 光点
    for (const auto& b : m_bubbles)
    {
        double y = fmod(b.ny - t * b.speed + 1.0, 1.0);
        double x = b.nx * w + sin(t * 1.3 + b.phase) * 16.0;
        int a = static_cast<int>(55 + 70 * (0.5 + 0.5 * sin(t * 2.0 + b.phase)));
        double rad = b.r * b.depth;
        p.setPen(QPen(QColor(170, 235, 255, a), 1.2));
        p.setBrush(QColor(170, 235, 255, a / 4));
        p.drawEllipse(QPointF(x, y * h), rad, rad);
    }
}
