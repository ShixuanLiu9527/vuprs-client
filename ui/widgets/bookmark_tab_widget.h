#ifndef VUPRS_CLIENT_BOOKMARK_TAB_WIDGET_H
#define VUPRS_CLIENT_BOOKMARK_TAB_WIDGET_H

#include <QTabWidget>
#include <QVector>

class QFrame;
class QPushButton;
class QStackedWidget;

namespace vuprs
{
    namespace client
    {
        class BookmarkTabWidget : public QTabWidget
        {
            Q_OBJECT

        public:
            explicit BookmarkTabWidget(QWidget *parent = nullptr);

            void relayoutTabs();

        protected:
            void tabInserted(int index) override;
            void tabRemoved(int index) override;
            void resizeEvent(QResizeEvent *event) override;
            void showEvent(QShowEvent *event) override;

        private:
            void updateTabState();

            QFrame *card_ = nullptr;
            QStackedWidget *stack_ = nullptr;
            QVector<QPushButton *> buttons_;
        };
    }
}

#endif
