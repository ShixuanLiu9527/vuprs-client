#include "ui/widgets/bookmark_tab_widget.h"

#include <algorithm>
#include <QFontMetrics>
#include <QFrame>
#include <QLayout>
#include <QMargins>
#include <QPushButton>
#include <QResizeEvent>
#include <QShowEvent>
#include <QStackedWidget>
#include <QTabBar>
#include <QTimer>

namespace
{
    constexpr int kTabHeight = 34;
    constexpr int kTabOverlap = 12;
    constexpr int kTabGap = 4;
}

vuprs::client::BookmarkTabWidget::BookmarkTabWidget(QWidget *parent)
    : QTabWidget(parent)
{
    this->tabBar()->hide();
    this->card_ = new QFrame(this);
    this->card_->setObjectName(QStringLiteral("bookmarkCard"));
    this->card_->setAttribute(Qt::WA_StyledBackground, true);
    this->stack_ = this->findChild<QStackedWidget *>();
    if (this->stack_ != nullptr)
    {
        this->stack_->setFrameShape(QFrame::NoFrame);
        this->stack_->setAutoFillBackground(false);
        this->stack_->setAttribute(Qt::WA_TranslucentBackground, true);
        this->card_->stackUnder(this->stack_);
    }
    connect(this, &QTabWidget::currentChanged, this, [this](int)
            { this->updateTabState(); });
}

void vuprs::client::BookmarkTabWidget::tabInserted(int index)
{
    QTabWidget::tabInserted(index);
    auto *button = new QPushButton(this);
    button->setObjectName(QStringLiteral("bookmarkTab"));
    button->setCheckable(true);
    button->setCursor(Qt::PointingHandCursor);
    this->buttons_.insert(index, button);
    connect(button, &QPushButton::clicked, this, [this, button]()
            {
                const int button_index = this->buttons_.indexOf(button);
                if (button_index >= 0)
                    this->setCurrentIndex(button_index);
            });
    if (QWidget *page = this->widget(index); page != nullptr && page->layout() != nullptr)
    {
        QMargins margins = page->layout()->contentsMargins();
        margins.setTop(margins.top() + kTabHeight);
        page->layout()->setContentsMargins(margins);
    }
    QTimer::singleShot(0, this, [this]()
                       { this->relayoutTabs(); });
    this->relayoutTabs();
    this->updateTabState();
}

void vuprs::client::BookmarkTabWidget::tabRemoved(int index)
{
    if (index >= 0 && index < this->buttons_.size())
    {
        QPushButton *button = this->buttons_.takeAt(index);
        delete button;
    }
    QTabWidget::tabRemoved(index);
    this->relayoutTabs();
    this->updateTabState();
}

void vuprs::client::BookmarkTabWidget::resizeEvent(QResizeEvent *event)
{
    QTabWidget::resizeEvent(event);
    this->relayoutTabs();
}

void vuprs::client::BookmarkTabWidget::showEvent(QShowEvent *event)
{
    QTabWidget::showEvent(event);
    this->relayoutTabs();
}

void vuprs::client::BookmarkTabWidget::relayoutTabs()
{
    if (this->buttons_.isEmpty() || this->card_ == nullptr)
        return;

    int x = 0;
    for (int i = 0; i < this->buttons_.size(); ++i)
    {
        QPushButton *button = this->buttons_[i];
        button->setText(this->tabText(i));
        button->ensurePolished();
        const int width = qMax(88, button->fontMetrics().horizontalAdvance(button->text()) + 40);
        button->setGeometry(x, 0, width, kTabHeight);
        x += width + kTabGap;
    }

    const int card_top = kTabHeight - kTabOverlap;
    this->card_->setGeometry(0, card_top, this->width(), this->height() - card_top);
    this->updateTabState();
}

void vuprs::client::BookmarkTabWidget::updateTabState()
{
    if (this->card_ == nullptr)
        return;
    if (this->stack_ != nullptr)
        this->card_->stackUnder(this->stack_);

    for (int i = 0; i < this->buttons_.size(); ++i)
    {
        const bool selected = i == this->currentIndex();
        this->buttons_[i]->setChecked(selected);
        if (selected)
            this->buttons_[i]->raise();
        else
            this->buttons_[i]->stackUnder(this->card_);
    }
}
