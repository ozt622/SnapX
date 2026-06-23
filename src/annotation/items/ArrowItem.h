#ifndef ARROWITEM_H
#define ARROWITEM_H

#include "AnnotationItem.h"

class ArrowItem : public AnnotationItem {
public:
    ArrowItem(const QPointF& start = QPointF(), const QPointF& end = QPointF());

    void paint(QPainter* painter) override;
    QRectF boundingRect() const override;
    bool contains(const QPointF& point) const override;
    void moveBy(const QPointF& delta) override;

    QJsonObject toJson() const override;
    void fromJson(const QJsonObject& json) override;

    QPointF start;
    QPointF end;
};

#endif
