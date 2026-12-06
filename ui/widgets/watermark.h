#ifndef VUPRS_CLIENT_WATERMARK_H
#define VUPRS_CLIENT_WATERMARK_H

class QPainter;
class QRect;

namespace vuprs
{
    namespace client
    {
        void drawAppWatermark(QPainter &painter, const QRect &area);
    }
}

#endif
