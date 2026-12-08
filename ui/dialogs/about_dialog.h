#ifndef VUPRS_CLIENT_ABOUT_DIALOG_H
#define VUPRS_CLIENT_ABOUT_DIALOG_H

#include <QDialog>

namespace vuprs
{
    namespace client
    {
        class AboutDialog : public QDialog
        {
            Q_OBJECT

        public:
            explicit AboutDialog(QWidget *parent = nullptr);
        };
    }
}

#endif
