#include "EllipseItem.h"
#include <QPainter>

EllipseItem::EllipseItem(const QRectF& rect)
    : ellipseRect(rect.isValid() ? rect : QRectF(0, 0, 100, 80))
{
}

void EllipseItem::paint(QPainter* painter)
{
    painter->save();
    QPen pen(color, lineWidth);
    painter->setPen(pen);
    painter->setBrush(Qt::NoBrush);
    painter->drawEllipse(ellipseRect);
    painter->restore();
}

QRectF EllipseItem::boundingRect() const
{
    int pad = lineWidth + 4;
    return ellipseRect.adjusted(-pad, -pad, pad, pad);
}

bool EllipseItem::contains(const QPointF& point) const
{
    int pad = lineWidth + 3;
    return ellipseRect.adjusted(-pad, -pad, pad, pad).contains(point);
}

void EllipseItem::moveBy(const QPointF& delta)
{
    ellipseRect.translate(delta);
}

QJsonObject EllipseItem::toJson() const
{
    QJsonObject obj;
    obj["type"] = "ellipse";
    obj["x"] = ellipseRect.x();
    obj["y"] = ellipseRect.y();
    obj["w"] = ellipseRect.width();
    obj["h"] = ellipseRect.height();
    obj["color"] = color.name();
    obj["lineWidth"] = lineWidth;
    return obj;
}

void EllipseItem::fromJson(const QJsonObject& json)
{
    ellipseRect = QRectF(json["x"].toDouble(), json["y"].toDouble(),
                         json["w"].toDouble(), json["h"].toDouble());
    color = QColor(json["color"].toString());
    lineWidth = json["lineWidth"].toInt(2);
}
