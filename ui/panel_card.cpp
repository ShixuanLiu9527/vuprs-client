#include "ui/panel_card.h"

#include <QHBoxLayout>
#include <QLabel>
#include <QVBoxLayout>

vuprs::client::PanelCard::PanelCard(const QString &title, QWidget *parent)
    : QFrame(parent)
{
    this->setObjectName(QStringLiteral("panelCard"));
    this->setAttribute(Qt::WA_StyledBackground, true);

    auto *outer = new QVBoxLayout(this);
    outer->setContentsMargins(12, 10, 12, 12);
    outer->setSpacing(8);

    auto *header = new QHBoxLayout;
    header->setContentsMargins(0, 0, 0, 0);
    header->setSpacing(8);

    auto *accent = new QFrame;
    accent->setObjectName(QStringLiteral("panelAccent"));
    accent->setFixedSize(3, 14);
    header->addWidget(accent);

    this->titleLabel_ = new QLabel(title);
    this->titleLabel_->setObjectName(QStringLiteral("panelTitle"));
    header->addWidget(this->titleLabel_, 1);
    outer->addLayout(header);

    this->content_ = new QVBoxLayout;
    this->content_->setContentsMargins(0, 0, 0, 0);
    this->content_->setSpacing(6);
    outer->addLayout(this->content_, 1);
}

void vuprs::client::PanelCard::setTitle(const QString &title)
{
    this->titleLabel_->setText(title);
}
