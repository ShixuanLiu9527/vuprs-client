#include "ui/widgets/watermark.h"

#include <QColor>
#include <QPainter>
#include <QPainterPath>
#include <QPainterPathStroker>
#include <QPointF>
#include <QRect>
#include <QRectF>

namespace
{
    const QRectF kFilledRect(54.875, 71.125, 130.0, 130.0);
    const QRectF kEmptyRect(67.875, 58.125, 130.0, 130.0);
    constexpr qreal kEmptyStroke = 6.5;

    QPainterPath BigLobePath()
    {
        QPainterPath path;
        path.moveTo(130.28, 125.72);
        path.cubicTo(QPointF(119.08, 135.05), QPointF(89.24, 135.51), QPointF(73.28, 151.46));
        path.cubicTo(QPointF(64.65, 160.09), QPointF(64.65, 174.09), QPointF(73.28, 182.72));
        path.cubicTo(QPointF(81.91, 191.35), QPointF(95.91, 191.35), QPointF(104.54, 182.72));
        path.cubicTo(QPointF(120.49, 166.76), QPointF(120.95, 136.92), QPointF(130.28, 125.72));
        path.closeSubpath();
        return path;
    }

    QPainterPath SmallLobePath()
    {
        QPainterPath path;
        path.moveTo(130.28, 125.72);
        path.cubicTo(QPointF(137.89, 119.44), QPointF(158.07, 119.99), QPointF(168.88, 109.18));
        path.cubicTo(QPointF(174.98, 103.09), QPointF(174.98, 93.21), QPointF(168.88, 87.12));
        path.cubicTo(QPointF(162.79, 81.02), QPointF(152.91, 81.02), QPointF(146.82, 87.12));
        path.cubicTo(QPointF(136.01, 97.93), QPointF(136.56, 118.11), QPointF(130.28, 125.72));
        path.closeSubpath();
        return path;
    }

    const QPainterPath &EmblemPath()
    {
        static const QPainterPath path = []()
        {
            QPainterPath shape;
            shape.setFillRule(Qt::OddEvenFill);
            shape.addRect(kFilledRect);
            shape.addPath(BigLobePath());
            shape.addPath(SmallLobePath());
            return shape;
        }();
        return path;
    }

    const QPainterPath &OutlinePath()
    {
        static const QPainterPath path = []()
        {
            QPainterPath outline;
            outline.addRect(kEmptyRect);
            QPainterPathStroker stroker;
            stroker.setWidth(kEmptyStroke);
            stroker.setJoinStyle(Qt::MiterJoin);
            QPainterPath filled;
            filled.addRect(kFilledRect);
            return stroker.createStroke(outline).subtracted(filled);
        }();
        return path;
    }
}

void vuprs::client::drawAppWatermark(QPainter &painter, const QRect &area)
{
    if (area.width() <= 0 || area.height() <= 0)
        return;
    const int side = qMin(area.width(), area.height());
    if (side < 48)
        return;

    const qreal drawn_side = side * 0.95;
    const qreal scale = drawn_side / 256.0;
    const QPointF center(area.x() + area.width() / 2.0, area.y() + area.height() / 2.0);

    painter.save();
    painter.setRenderHint(QPainter::Antialiasing, true);
    painter.translate(center.x() - drawn_side / 2.0, center.y() - drawn_side / 2.0);
    painter.scale(scale, scale);

    const QColor color(190, 205, 220, 28);
    painter.fillPath(OutlinePath(), color);
    painter.fillPath(EmblemPath(), color);
    painter.restore();
}

QRect vuprs::client::watermarkTextRect(const QRect &area, int textHeight)
{
    if (area.width() <= 0 || area.height() <= 0 || textHeight <= 0)
        return area;
    const int side = qMin(area.width(), area.height());
    if (side < 48)
        return area;

    const qreal drawn_side = side * 0.95;
    const qreal center_y = area.y() + area.height() / 2.0;
    const qreal emblem_bottom = center_y + (201.125 - 128.0) / 256.0 * drawn_side;
    const int gap = qMax(6, qRound(side * 0.03));
    const int area_bottom = area.y() + area.height();
    int top = qRound(emblem_bottom) + gap;
    top = qMin(top, area_bottom - textHeight);
    top = qMax(area.y(), top);
    return QRect(area.x(), top, area.width(), textHeight);
}
