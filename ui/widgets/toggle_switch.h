#ifndef VUPRS_CLIENT_TOGGLE_SWITCH_H
#define VUPRS_CLIENT_TOGGLE_SWITCH_H

#include <QAbstractButton>
#include <QPropertyAnimation>
#include <QRectF>

namespace vuprs
{
    namespace client
    {
        /** @brief Compact sliding on/off switch. */
        class ToggleSwitch : public QAbstractButton
        {
            Q_OBJECT
            Q_PROPERTY(qreal position READ position WRITE setPosition)

        public:
            explicit ToggleSwitch(QWidget *parent = nullptr);

            QSize sizeHint() const override;

            qreal position() const { return this->position_; }
            void setPosition(qreal position);

        protected:
            void paintEvent(QPaintEvent *event) override;
            void mousePressEvent(QMouseEvent *event) override;
            void mouseMoveEvent(QMouseEvent *event) override;
            void mouseReleaseEvent(QMouseEvent *event) override;

        private:
            QRectF trackRect() const;
            void setPositionFromX(double x);

            qreal position_ = 0.0;
            bool dragging_ = false;
            QPropertyAnimation *animation_ = nullptr;
        };
    }
}

#endif
