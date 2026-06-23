#ifndef ANNOTATIONCANVAS_H
#define ANNOTATIONCANVAS_H

#include <QGraphicsView>
#include <QUndoStack>
#include <QList>
#include <QPointF>
#include <QColor>

class QGraphicsScene;
class QGraphicsPixmapItem;
class AnnotationItem;
class RectItem;
class EllipseItem;
class ArrowItem;
class PenItem;
class TextItem;

class AnnotationCanvas : public QGraphicsView {
    Q_OBJECT
public:
    enum Tool {
        Select,
        Rect,
        Ellipse,
        Arrow,
        Pen,
        Text
    };

    explicit AnnotationCanvas(QWidget* parent = nullptr);
    ~AnnotationCanvas() override;

    void setImage(const QPixmap& pixmap);
    QPixmap renderAnnotatedImage() const;
    void undo();
    void redo();

    void setCurrentTool(Tool tool);
    Tool currentTool() const { return m_currentTool; }

    void setPenColor(const QColor& color);
    QColor penColor() const { return m_penColor; }

    void setPenWidth(int width);
    int penWidth() const { return m_penWidth; }

    void setFontSize(int size);
    int fontSize() const { return m_fontSize; }

signals:
    void toolChanged(int tool);
    void undoAvailable(bool available);
    void redoAvailable(bool available);

protected:
    void drawForeground(QPainter* painter, const QRectF& rect) override;
    void mousePressEvent(QMouseEvent* event) override;
    void mouseMoveEvent(QMouseEvent* event) override;
    void mouseReleaseEvent(QMouseEvent* event) override;

private:
    AnnotationItem* itemAt(const QPointF& scenePos) const;
    void updateUndoRedoState();
    QPointF mapToSceneSafe(const QPoint& screenPos) const;
    void deleteAllItems();

    Tool m_currentTool = Select;
    QColor m_penColor = Qt::red;
    int m_penWidth = 2;
    int m_fontSize = 16;

    QGraphicsScene* m_scene = nullptr;
    QGraphicsPixmapItem* m_imageItem = nullptr;

    QList<AnnotationItem*> m_items;
    QUndoStack m_undoStack;

    // Temporary drawing state
    AnnotationItem* m_tempItem = nullptr;
    QPointF m_dragStartPos;
    QPointF m_dragLastPos;
    bool m_drawing = false;

    // Selection / move state
    AnnotationItem* m_selectedItem = nullptr;
    QPointF m_moveOriginPos;
    QPointF m_moveLastPos;
    bool m_moving = false;
};

#endif // ANNOTATIONCANVAS_H
