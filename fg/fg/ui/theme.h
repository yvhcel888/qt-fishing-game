#pragma once
#include <QApplication>
#include <QWidget>
#include <QPixmap>
#include <QString>
#include <QTimer>
#include <vector>
using namespace std;

// 把 assets/... 相对路径解析成实际文件路径（兼容从工程目录或 exe 目录启动）
QString asset_path(const QString& rel);
// 全局界面风格（Fusion + QSS + 字体）
void apply_ui_style(QApplication& app);
// 播放 assets/selected/sfx 下的 wav 音效，传空串停止播放
void play_sound(const QString& name);
// 按目标尺寸居中裁切并加圆角
QPixmap cover_pixmap(const QString& path, int w, int h);

// 带背景图（或深海渐变）和漂浮气泡光点的页面底板
class bg_widget : public QWidget
{
public:
    explicit bg_widget(const QString& bg_rel, QWidget* parent = nullptr, bool bubbles = true);

protected:
    void paintEvent(QPaintEvent*) override;
    void resizeEvent(QResizeEvent* event) override;

private:
    struct bubble {
        double nx = 0.0;
        double ny = 0.0;
        double r = 2.0;
        double speed = 0.02;
        double phase = 0.0;
        double depth = 1.0;
    };

    QPixmap m_bg;
    QPixmap m_scaled;
    QSize m_scaled_for;
    vector<bubble> m_bubbles;
    QTimer* timer = nullptr;
    double phase = 0.0;
};
