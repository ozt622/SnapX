#include "TextItem.h"
#include <QPainter>
#include <QFontMetrics>
#include <QJsonObject>

TextItem::TextItem(const QPointF& pos, const QString& txt)
    : position(pos), text(txt)
{
    font.setPointSize(16);
}

void TextItem::paint(QPainter* painter)
{
    if (text.isEmpty())
        return;

    painter->save();
    painter->setFont(font);
    painter->setPen(color);
    painter->setBrush(Qt::NoBrush);
    painter->drawText(position, text);
    painter->restore();
}

QRectF TextItem::boundingRect() const
{
    if (text.isEmpty())
        return QRectF(position, QSizeF(0, 0));

    QFontMetricsF metrics(font);
    QRectF textRect = metrics.boundingRect(text);
    textRect.translate(position);
    // Add small padding
    return textRect.adjusted(-2, -2, 2, 2);
}

bool TextItem::contains(const QPointF& point) const
{
    return boundingRect().contains(point);
}

void TextItem::moveBy(const QPointF& delta)
{
    position += delta;
}

QJsonObject TextItem::toJson() const
{
    QJsonObject obj;
    obj["type"] = "text";
    obj["x"] = position.x();
    obj["y"] = position.y();
    obj["text"] = text;
    obj["color"] = color.name();
    obj["lineWidth"] = lineWidth;
    obj["fontFamily"] = font.family();
    obj["fontSize"] = font.pointSize();
    obj["fontBold"] = font.bold();
    obj["fontItalic"] = font.italic();
    return obj;
}

void TextItem::fromJson(const QJsonObject& json)
{
    position = QPointF(json["x"].toDouble(), json["y"].toDouble());
    text = json["text"].toString();
    color = QColor(json["color"].toString());
    lineWidth = json["lineWidth"].toInt(2);

    font.setFamily(json["fontFamily"].toString(font.family()));
    font.setPointSize(json["fontSize"].toInt(font.pointSize()));
    font.setBold(json["fontBold"].toBool(false));
    font.setItalic(json["fontItalic"].toBool(false));
}
