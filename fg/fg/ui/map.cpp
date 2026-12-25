#include "ui.h"
#include "sql/pond.h"
#include "sql/rod.h"
#include "theme.h"
#include "fishing.h"
#include <QFrame>
#include <QGridLayout>
#include <QStyle>
#include <memory>
#include <functional>
using namespace std;

extern MYSQL* conn;

// 鱼塘卡片：点击选中，回调通知外层刷新选中状态
class pond_card : public QFrame
{
public:
    explicit pond_card(int pond_id, QWidget* parent = nullptr)
        : QFrame(parent), m_pond_id(pond_id)
    {
        setCursor(Qt::PointingHandCursor);
    }

    int pond_id() const { return m_pond_id; }
    function<void(int)> on_pick;

protected:
    void mousePressEvent(QMouseEvent* event) override
    {
        if (event->button() == Qt::LeftButton && on_pick) on_pick(m_pond_id);
        QFrame::mousePressEvent(event);
    }

private:
    int m_pond_id = 0;
};

void to_pond(int id, string user)
{
    open_fishing_scene(id, user);
}

void select_map(MYSQL* conn, string user)
{
    vector<pond_info> list = get_pond(conn);
    bg_widget* smw = new bg_widget("");
    smw->setWindowTitle("基于Qt与MySQL的钓鱼养成游戏设计与实现 - 选择鱼塘");
    smw->setAttribute(Qt::WA_DeleteOnClose);
    smw->resize(920, 700);

    QLabel* title_l = new QLabel("选择鱼塘");
    title_l->setObjectName("pageTitle");
    title_l->setAlignment(Qt::AlignCenter);
    QLabel* sub_l = new QLabel("挑一处心仪的钓点，开始今天的垂钓");
    sub_l->setObjectName("heroSub");
    sub_l->setAlignment(Qt::AlignCenter);

    QLabel* dl = new QLabel("描述：");
    QLabel* ddl = new QLabel;
    ddl->setWordWrap(true);
    ddl->setStyleSheet("font-size:14px; color:#cfe8f7;");
    QHBoxLayout* dh = new QHBoxLayout;
    dh->addWidget(dl);
    dh->addWidget(ddl, 1);

    QPushButton* cpb = new QPushButton("进入鱼塘");
    cpb->setObjectName("primaryBtn");
    cpb->setFixedSize(160, 42);
    cpb->setCursor(Qt::PointingHandCursor);

    QHBoxLayout* bottom_hbl = new QHBoxLayout;
    bottom_hbl->setSpacing(14);
    bottom_hbl->addLayout(dh, 1);
    bottom_hbl->addWidget(cpb);

    QGridLayout* grid = new QGridLayout;
    grid->setSpacing(18);

    // 选中状态放在堆上，供卡片回调和确定按钮共享
    struct pick_state {
        int selected_id = -1;
        vector<pond_info> ponds;
        vector<pond_card*> cards;
        QLabel* desc_label = nullptr;
    };
    auto state = make_shared<pick_state>();
    state->ponds = list;
    state->desc_label = ddl;
    state->selected_id = list.empty() ? -1 : list[0].id;

    auto refresh_cards = [state]() {
        for (pond_card* c : state->cards)
        {
            c->setProperty("selected", c->pond_id() == state->selected_id);
            c->style()->unpolish(c);
            c->style()->polish(c);
            c->update();
        }
        for (const auto& p : state->ponds)
        {
            if (p.id == state->selected_id)
            {
                state->desc_label->setText(QString("当前选择：") + QString::fromStdString(p.name)
                    + " — " + QString::fromStdString(p.description));
                break;
            }
        }
        };

    for (int i = 0; i < (int)list.size(); i++)
    {
        const pond_info& p = list[i];
        pond_card* card = new pond_card(p.id);
        card->setObjectName("pondCard");
        card->setFixedSize(404, 246);

        QLabel* img_l = new QLabel;
        img_l->setFixedSize(376, 152);
        img_l->setPixmap(cover_pixmap(asset_path(QString::fromStdString(p.bg_image)), 376, 152));
        img_l->setAttribute(Qt::WA_TransparentForMouseEvents);

        QLabel* name_l = new QLabel(QString::fromStdString(p.name));
        name_l->setStyleSheet("font-size:18px; font-weight:700; color:#ffffff;");
        name_l->setAttribute(Qt::WA_TransparentForMouseEvents);

        QLabel* desc_l = new QLabel(QString::fromStdString(p.description));
        desc_l->setWordWrap(true);
        desc_l->setStyleSheet("font-size:12px; color:#a9d2e8;");
        desc_l->setAttribute(Qt::WA_TransparentForMouseEvents);

        QVBoxLayout* card_vbl = new QVBoxLayout(card);
        card_vbl->setContentsMargins(14, 12, 14, 12);
        card_vbl->setSpacing(6);
        card_vbl->addWidget(img_l, 0, Qt::AlignHCenter);
        card_vbl->addWidget(name_l);
        card_vbl->addWidget(desc_l);

        card->on_pick = [state, refresh_cards](int id) {
            state->selected_id = id;
            refresh_cards();
            };
        state->cards.push_back(card);
        grid->addWidget(card, i / 2, i % 2, Qt::AlignCenter);
    }

    QVBoxLayout* main_layout = new QVBoxLayout;
    main_layout->setContentsMargins(30, 20, 30, 20);
    main_layout->setSpacing(8);
    main_layout->addWidget(title_l);
    main_layout->addWidget(sub_l);
    main_layout->addSpacing(6);
    main_layout->addLayout(grid);
    main_layout->addStretch(1);
    main_layout->addLayout(bottom_hbl);

    smw->setLayout(main_layout);
    refresh_cards();
    smw->show();

    QObject::connect(cpb, &QPushButton::clicked, [=]() {
        int id = state->selected_id;
        if (id < 0)
        {
            QMessageBox::warning(smw, "提示", "请选择鱼塘");
            return;
        }
        smw->close();
        to_pond(id, user);
        });
}
