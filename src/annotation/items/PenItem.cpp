#include "PenItem.h"
#include <QPainter>
#include <QJsonArray>
#include <QJsonObject>
#include <QtMath>

PenItem::PenItem()
{
}

void PenItem::paint(QPainter* painter)
{
    if (points.size() < 2)
        return;

    painter->save();
    QPen pen(color, lineWidth);
    pen.setCapStyle(Qt::RoundCap);
    pen.setJoinStyle(Qt::RoundJoin);
    painter->setPen(pen);
    painter->setBrush(Qt::NoBrush);

    // Draw polyline through all points
    for (int i = 0; i < points.size() - 1; ++i) {
        painter->drawLine(points[i], points[i + 1]);
    }

    painter->restore();
}

QRectF PenItem::boundingRect() const
{
    if (points.isEmpty())
        return QRectF();

    qreal minX = points.first().x();
    qreal minY = points.first().y();
    qreal maxX = minX;
    qreal maxY = minY;

    for (const auto& p : points) {
        if (p.x() < minX) minX = p.x();
        if (p.y() < minY) minY = p.y();
        if (p.x() > maxX) maxX = p.x();
        if (p.y() > maxY) maxY = p.y();
    }

    int pad = lineWidth + 4;
    return QRectF(QPointF(minX - pad, minY - pad),
                  QPointF(maxX + pad, maxY + pad));
}

bool PenItem::contains(const QPointF& point) const
{
    if (points.isEmpty())
        return false;

    if (points.size() == 1)
        return QLineF(point, points.first()).length() <= (lineWidth + 5);

    qreal tolerance = lineWidth + 5;

    // Check distance to each segment
    for (int i = 0; i < points.size() - 1; ++i) {
        const QPointF& p1 = points[i];
        const QPointF& p2 = points[i + 1];

        qreal dx = p2.x() - p1.x();
        qreal dy = p2.y() - p1.y();
        qreal lenSq = dx * dx + dy * dy;

        if (lenSq < 1e-9) {
            // Degenerate segment - just check point distance
            if (QLineF(point, p1).length() <= tolerance)
                return true;
            continue;
        }

        qreal dot = (point.x() - p1.x()) * dx + (point.y() - p1.y()) * dy;
        qreal t = dot / lenSq;

        qreal dist;
        if (t < 0.0) {
            dist = QLineF(point, p1).length();
        } else if (t > 1.0) {
            dist = QLineF(point, p2).length();
        } else {
            qreal cross = (point.x() - p1.x()) * dy - (point.y() - p1.y()) * dx;
            dist = std::abs(cross) / std::sqrt(lenSq);
        }

        if (dist <= tolerance)
            return true;
    }

    return false;
}

void PenItem::moveBy(const QPointF& delta)
{
    for (auto& p : points)
        p += delta;
}

QJsonObject PenItem::toJson() const
{
    QJsonObject obj;
    obj["type"] = "pen";
    obj["color"] = color.name();
    obj["lineWidth"] = lineWidth;

    QJsonArray pts;
    for (const auto& p : points) {
        QJsonObject pt;
        pt["x"] = p.x();
        pt["y"] = p.y();
        pts.append(pt);
    }
    obj["points"] = pts;

    return obj;
}

void PenItem::fromJson(const QJsonObject& json)
{
    color = QColor(json["color"].toString());
    lineWidth = json["lineWidth"].toInt(2);

    points.clear();
    QJsonArray pts = json["points"].toArray();
    for (const auto& v : pts) {
        QJsonObject pt = v.toObject();
        points.append(QPointF(pt["x"].toDouble(), pt["y"].toDouble()));
    }
}
