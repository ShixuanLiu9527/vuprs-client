#ifndef VUPRS_CLIENT_WATERMARK_H
#define VUPRS_CLIENT_WATERMARK_H

#include <QRect>

class QPainter;

namespace vuprs
{
    namespace client
    {
        void drawAppWatermark(QPainter &painter, const QRect &area);
        QRect watermarkTextRect(const QRect &area, int textHeight);
    }
}

#endif
