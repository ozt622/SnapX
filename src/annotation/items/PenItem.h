#ifndef PENITEM_H
#define PENITEM_H

#include "AnnotationItem.h"
#include <QList>
#include <QPointF>

class PenItem : public AnnotationItem {
public:
    PenItem();

    void paint(QPainter* painter) override;
    QRectF boundingRect() const override;
    bool contains(const QPointF& point) const override;
    void moveBy(const QPointF& delta) override;

    QJsonObject toJson() const override;
    void fromJson(const QJsonObject& json) override;

    QList<QPointF> points;
};

#endif
