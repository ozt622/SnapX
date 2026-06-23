#ifndef ANNOTATIONITEM_H
#define ANNOTATIONITEM_H

#include <QColor>
#include <QJsonObject>
#include <QPainter>
#include <QRectF>

class AnnotationItem {
public:
    virtual ~AnnotationItem() = default;
    virtual void paint(QPainter* painter) = 0;
    virtual QRectF boundingRect() const = 0;
    virtual bool contains(const QPointF& point) const = 0;
    virtual void moveBy(const QPointF& delta) = 0;

    virtual QJsonObject toJson() const = 0;
    virtual void fromJson(const QJsonObject& json) = 0;

    QColor color = Qt::red;
    int lineWidth = 2;
};

#endif
