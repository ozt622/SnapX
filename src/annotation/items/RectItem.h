#ifndef RECTITEM_H
#define RECTITEM_H

#include "AnnotationItem.h"

class RectItem : public AnnotationItem {
public:
    RectItem(const QRectF& rect = QRectF());

    void paint(QPainter* painter) override;
    QRectF boundingRect() const override;
    bool contains(const QPointF& point) const override;
    void moveBy(const QPointF& delta) override;

    QJsonObject toJson() const override;
    void fromJson(const QJsonObject& json) override;

    QRectF rect;
};

#endif
