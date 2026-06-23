#ifndef TEXTITEM_H
#define TEXTITEM_H

#include "AnnotationItem.h"
#include <QFont>
#include <QPointF>
#include <QString>

class TextItem : public AnnotationItem {
public:
    TextItem(const QPointF& pos = QPointF(), const QString& txt = QString());

    void paint(QPainter* painter) override;
    QRectF boundingRect() const override;
    bool contains(const QPointF& point) const override;
    void moveBy(const QPointF& delta) override;

    QJsonObject toJson() const override;
    void fromJson(const QJsonObject& json) override;

    QPointF position;
    QString text;
    QFont font;
};

#endif
