#include "RectItem.h"
#include <QPainter>
#include <QJsonArray>

RectItem::RectItem(const QRectF& r)
    : rect(r.isValid() ? r : QRectF(0, 0, 100, 80))
{
}

void RectItem::paint(QPainter* painter)
{
    painter->save();
    QPen pen(color, lineWidth);
    painter->setPen(pen);
    painter->setBrush(Qt::NoBrush);
    painter->drawRect(rect);
    painter->restore();
}

QRectF RectItem::boundingRect() const
{
    int pad = lineWidth + 4;
    return rect.adjusted(-pad, -pad, pad, pad);
}

bool RectItem::contains(const QPointF& point) const
{
    int pad = lineWidth + 3;
    return rect.adjusted(-pad, -pad, pad, pad).contains(point);
}

void RectItem::moveBy(const QPointF& delta)
{
    rect.translate(delta);
}

QJsonObject RectItem::toJson() const
{
    QJsonObject obj;
    obj["type"] = "rect";
    obj["x"] = rect.x();
    obj["y"] = rect.y();
    obj["w"] = rect.width();
    obj["h"] = rect.height();
    obj["color"] = color.name();
    obj["lineWidth"] = lineWidth;
    return obj;
}

void RectItem::fromJson(const QJsonObject& json)
{
    rect = QRectF(json["x"].toDouble(), json["y"].toDouble(),
                  json["w"].toDouble(), json["h"].toDouble());
    color = QColor(json["color"].toString());
    lineWidth = json["lineWidth"].toInt(2);
}
