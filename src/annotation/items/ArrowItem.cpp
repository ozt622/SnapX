#include "ArrowItem.h"
#include <QPainter>
#include <QtMath>
#include <QJsonObject>

ArrowItem::ArrowItem(const QPointF& s, const QPointF& e)
    : start(s), end(e)
{
}

void ArrowItem::paint(QPainter* painter)
{
    if (start == end)
        return;

    painter->save();
    QPen pen(color, lineWidth);
    pen.setCapStyle(Qt::RoundCap);
    pen.setJoinStyle(Qt::RoundJoin);
    painter->setPen(pen);
    painter->setBrush(color);

    // Draw the main line
    painter->drawLine(start, end);

    // Draw arrowhead
    const qreal arrowSize = 12.0;
    QLineF line(start, end);
    qreal angle = std::atan2(-line.dy(), line.dx());

    const qreal pi = 3.14159265358979323846;

    QPointF arrowP1 = end + QPointF(std::sin(angle - pi / 3.0) * arrowSize,
                                     std::cos(angle - pi / 3.0) * arrowSize);
    QPointF arrowP2 = end + QPointF(std::sin(angle + pi / 3.0) * arrowSize,
                                     std::cos(angle + pi / 3.0) * arrowSize);

    QPolygonF arrowHead;
    arrowHead << end << arrowP1 << arrowP2;
    painter->drawPolygon(arrowHead);

    painter->restore();
}

QRectF ArrowItem::boundingRect() const
{
    if (start == end)
        return QRectF(start, QSizeF(1, 1));

    const qreal arrowSize = 12.0;
    QLineF line(start, end);
    qreal angle = std::atan2(-line.dy(), line.dx());

    const qreal pi2 = 3.14159265358979323846;

    QPointF arrowP1 = end + QPointF(std::sin(angle - pi2 / 3.0) * arrowSize,
                                     std::cos(angle - pi2 / 3.0) * arrowSize);
    QPointF arrowP2 = end + QPointF(std::sin(angle + pi2 / 3.0) * arrowSize,
                                     std::cos(angle + pi2 / 3.0) * arrowSize);

    qreal minX = std::min({start.x(), end.x(), arrowP1.x(), arrowP2.x()});
    qreal minY = std::min({start.y(), end.y(), arrowP1.y(), arrowP2.y()});
    qreal maxX = std::max({start.x(), end.x(), arrowP1.x(), arrowP2.x()});
    qreal maxY = std::max({start.y(), end.y(), arrowP1.y(), arrowP2.y()});

    int pad = lineWidth + 4;
    return QRectF(QPointF(minX - pad, minY - pad),
                  QPointF(maxX + pad, maxY + pad));
}

bool ArrowItem::contains(const QPointF& point) const
{
    // Check if point is near the line segment
    if (start == end)
        return QLineF(point, start).length() <= (lineWidth + 5);

    // Distance from point to line segment
    qreal dot = (point.x() - start.x()) * (end.x() - start.x()) +
                (point.y() - start.y()) * (end.y() - start.y());
    qreal lenSq = (end.x() - start.x()) * (end.x() - start.x()) +
                  (end.y() - start.y()) * (end.y() - start.y());
    qreal t = dot / lenSq;

    qreal dist;
    if (t < 0.0) {
        dist = QLineF(point, start).length();
    } else if (t > 1.0) {
        dist = QLineF(point, end).length();
    } else {
        // Perpendicular distance
        qreal cross = (point.x() - start.x()) * (end.y() - start.y()) -
                      (point.y() - start.y()) * (end.x() - start.x());
        dist = std::abs(cross) / std::sqrt(lenSq);
    }

    return dist <= (lineWidth + 5);
}

void ArrowItem::moveBy(const QPointF& delta)
{
    start += delta;
    end += delta;
}

QJsonObject ArrowItem::toJson() const
{
    QJsonObject obj;
    obj["type"] = "arrow";
    obj["x1"] = start.x();
    obj["y1"] = start.y();
    obj["x2"] = end.x();
    obj["y2"] = end.y();
    obj["color"] = color.name();
    obj["lineWidth"] = lineWidth;
    return obj;
}

void ArrowItem::fromJson(const QJsonObject& json)
{
    start = QPointF(json["x1"].toDouble(), json["y1"].toDouble());
    end = QPointF(json["x2"].toDouble(), json["y2"].toDouble());
    color = QColor(json["color"].toString());
    lineWidth = json["lineWidth"].toInt(2);
}
