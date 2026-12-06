#ifndef VUPRS_CLIENT_WATERMARK_H
#define VUPRS_CLIENT_WATERMARK_H

#include <QColor>
#include <QRect>
#include <QString>

class QPainter;

namespace vuprs
{
    namespace client
    {
        void drawEmptyState(QPainter &painter, const QRect &area, const QString &text,
                            const QColor &textColor);
    }
}

#endif
