#ifndef ELLIPSEITEM_H
#define ELLIPSEITEM_H

#include "AnnotationItem.h"

class EllipseItem : public AnnotationItem {
public:
    EllipseItem(const QRectF& rect = QRectF());

    void paint(QPainter* painter) override;
    QRectF boundingRect() const override;
    bool contains(const QPointF& point) const override;
    void moveBy(const QPointF& delta) override;

    QJsonObject toJson() const override;
    void fromJson(const QJsonObject& json) override;

    QRectF ellipseRect;
};

#endif
