#include "AnnotationCanvas.h"
#include "items/AnnotationItem.h"
#include "items/RectItem.h"
#include "items/EllipseItem.h"
#include "items/ArrowItem.h"
#include "items/PenItem.h"
#include "items/TextItem.h"
#include "commands/AddItemCommand.h"
#include "commands/MoveItemCommand.h"

#include <QGraphicsScene>
#include <QGraphicsPixmapItem>
#include <QMouseEvent>
#include <QPainter>
#include <QPixmap>
#include <QInputDialog>

AnnotationCanvas::AnnotationCanvas(QWidget* parent)
    : QGraphicsView(parent)
    , m_currentTool(Select)
{
    m_scene = new QGraphicsScene(this);
    setScene(m_scene);

    setRenderHint(QPainter::Antialiasing);
    setDragMode(QGraphicsView::NoDrag);
    setTransformationAnchor(QGraphicsView::AnchorUnderMouse);
    setResizeAnchor(QGraphicsView::AnchorUnderMouse);
    setViewportUpdateMode(QGraphicsView::FullViewportUpdate);
    setHorizontalScrollBarPolicy(Qt::ScrollBarAsNeeded);
    setVerticalScrollBarPolicy(Qt::ScrollBarAsNeeded);
    setMouseTracking(true);
}

AnnotationCanvas::~AnnotationCanvas()
{
    deleteAllItems();
}

void AnnotationCanvas::setImage(const QPixmap& pixmap)
{
    // Clear existing items and scene content
    deleteAllItems();
    m_undoStack.clear();
    m_selectedItem = nullptr;

    m_scene->clear();
    m_imageItem = nullptr;

    // Set scene rect and add the image
    m_scene->setSceneRect(pixmap.rect());
    m_imageItem = m_scene->addPixmap(pixmap);
    m_imageItem->setZValue(-1);

    fitInView(m_scene->sceneRect(), Qt::KeepAspectRatio);

    updateUndoRedoState();
}

QPixmap AnnotationCanvas::renderAnnotatedImage() const
{
    QRectF sceneRect = m_scene->sceneRect();
    if (sceneRect.isEmpty())
        return QPixmap();

    QPixmap result(sceneRect.size().toSize());
    result.fill(Qt::white);

    QPainter painter(&result);
    painter.setRenderHint(QPainter::Antialiasing);

    // Render the scene (background image)
    m_scene->render(&painter);

    // Render annotation items on top
    for (auto* item : m_items) {
        item->paint(&painter);
    }

    painter.end();
    return result;
}

void AnnotationCanvas::undo()
{
    m_undoStack.undo();
    m_selectedItem = nullptr;
    viewport()->update();
}

void AnnotationCanvas::redo()
{
    m_undoStack.redo();
    m_selectedItem = nullptr;
    viewport()->update();
}

void AnnotationCanvas::setCurrentTool(Tool tool)
{
    if (m_currentTool != tool) {
        m_currentTool = tool;
        m_selectedItem = nullptr;
        m_drawing = false;

        if (tool == Select) {
            setCursor(Qt::ArrowCursor);
        } else {
            setCursor(Qt::CrossCursor);
        }

        emit toolChanged(static_cast<int>(tool));
    }
}

void AnnotationCanvas::setPenColor(const QColor& color)
{
    m_penColor = color;
}

void AnnotationCanvas::setPenWidth(int width)
{
    m_penWidth = qMax(1, width);
}

void AnnotationCanvas::setFontSize(int size)
{
    m_fontSize = qMax(1, size);
}

void AnnotationCanvas::drawForeground(QPainter* painter, const QRectF& /*rect*/)
{
    // Draw all annotation items
    for (auto* item : m_items) {
        item->paint(painter);
    }

    // Draw the temporary item being created
    if (m_tempItem) {
        m_tempItem->paint(painter);
    }
}

AnnotationItem* AnnotationCanvas::itemAt(const QPointF& scenePos) const
{
    // Search in reverse so top-most items are selected first
    for (int i = m_items.size() - 1; i >= 0; --i) {
        if (m_items[i]->contains(scenePos))
            return m_items[i];
    }
    return nullptr;
}

QPointF AnnotationCanvas::mapToSceneSafe(const QPoint& screenPos) const
{
    return mapToScene(screenPos);
}

void AnnotationCanvas::updateUndoRedoState()
{
    emit undoAvailable(m_undoStack.canUndo());
    emit redoAvailable(m_undoStack.canRedo());
}

void AnnotationCanvas::deleteAllItems()
{
    m_tempItem = nullptr;
    m_selectedItem = nullptr;
    qDeleteAll(m_items);
    m_items.clear();
}

void AnnotationCanvas::mousePressEvent(QMouseEvent* event)
{
    if (event->button() != Qt::LeftButton) {
        QGraphicsView::mousePressEvent(event);
        return;
    }

    QPointF scenePos = mapToSceneSafe(event->pos());

    switch (m_currentTool) {
    case Select: {
        m_selectedItem = itemAt(scenePos);
        if (m_selectedItem) {
            m_moving = true;
            m_moveOriginPos = scenePos;
            m_moveLastPos = scenePos;
            setCursor(Qt::ClosedHandCursor);
        }
        break;
    }
    case Rect: {
        m_drawing = true;
        m_dragStartPos = scenePos;
        m_tempItem = new RectItem(QRectF(scenePos, QSizeF(0, 0)));
        m_tempItem->color = m_penColor;
        m_tempItem->lineWidth = m_penWidth;
        break;
    }
    case Ellipse: {
        m_drawing = true;
        m_dragStartPos = scenePos;
        m_tempItem = new EllipseItem(QRectF(scenePos, QSizeF(0, 0)));
        m_tempItem->color = m_penColor;
        m_tempItem->lineWidth = m_penWidth;
        break;
    }
    case Arrow: {
        m_drawing = true;
        m_dragStartPos = scenePos;
        m_tempItem = new ArrowItem(scenePos, scenePos);
        m_tempItem->color = m_penColor;
        m_tempItem->lineWidth = m_penWidth;
        break;
    }
    case Pen: {
        m_drawing = true;
        m_dragLastPos = scenePos;
        m_tempItem = new PenItem();
        m_tempItem->color = m_penColor;
        m_tempItem->lineWidth = m_penWidth;
        static_cast<PenItem*>(m_tempItem)->points.append(scenePos);
        break;
    }
    case Text: {
        // Show input dialog for text
        bool ok = false;
        QString text = QInputDialog::getMultiLineText(this, tr("Enter Text"),
                                                       tr("Text:"), QString(), &ok);
        if (ok && !text.isEmpty()) {
            auto* textItem = new TextItem(scenePos, text);
            textItem->color = m_penColor;
            textItem->lineWidth = m_penWidth;
            textItem->font.setPointSize(m_fontSize);

            auto* cmd = new AddItemCommand(textItem, &m_items);
            m_undoStack.push(cmd);
            updateUndoRedoState();
        }
        viewport()->update();
        break;
    }
    }

    viewport()->update();
}

void AnnotationCanvas::mouseMoveEvent(QMouseEvent* event)
{
    QPointF scenePos = mapToSceneSafe(event->pos());

    switch (m_currentTool) {
    case Select: {
        if (m_moving && m_selectedItem) {
            QPointF delta = scenePos - m_moveLastPos;
            m_selectedItem->moveBy(delta);
            m_moveLastPos = scenePos;
            viewport()->update();
        } else {
            // Update cursor based on what's under mouse
            AnnotationItem* under = itemAt(scenePos);
            if (under && m_currentTool == Select) {
                setCursor(Qt::OpenHandCursor);
            } else {
                setCursor(Qt::ArrowCursor);
            }
        }
        break;
    }
    case Rect: {
        if (m_drawing && m_tempItem) {
            auto* ri = static_cast<RectItem*>(m_tempItem);
            QRectF r(m_dragStartPos, scenePos);
            ri->rect = r.normalized();
            viewport()->update();
        }
        break;
    }
    case Ellipse: {
        if (m_drawing && m_tempItem) {
            auto* ei = static_cast<EllipseItem*>(m_tempItem);
            QRectF r(m_dragStartPos, scenePos);
            ei->ellipseRect = r.normalized();
            viewport()->update();
        }
        break;
    }
    case Arrow: {
        if (m_drawing && m_tempItem) {
            auto* ai = static_cast<ArrowItem*>(m_tempItem);
            ai->end = scenePos;
            viewport()->update();
        }
        break;
    }
    case Pen: {
        if (m_drawing && m_tempItem) {
            auto* pi = static_cast<PenItem*>(m_tempItem);
            pi->points.append(scenePos);
            m_dragLastPos = scenePos;
            viewport()->update();
        }
        break;
    }
    case Text:
        break;
    }
}

void AnnotationCanvas::mouseReleaseEvent(QMouseEvent* event)
{
    if (event->button() != Qt::LeftButton)
        return;

    QPointF scenePos = mapToSceneSafe(event->pos());

    switch (m_currentTool) {
    case Select: {
        if (m_moving && m_selectedItem) {
            QPointF totalDelta = scenePos - m_moveOriginPos;
            if (!totalDelta.isNull()) {
                auto* cmd = new MoveItemCommand(m_selectedItem,
                                                 QPointF(), totalDelta);
                m_undoStack.push(cmd);
                updateUndoRedoState();
            }
            setCursor(Qt::OpenHandCursor);
        }
        m_moving = false;
        break;
    }
    case Rect:
    case Ellipse:
    case Pen: {
        if (m_drawing && m_tempItem) {
            auto* cmd = new AddItemCommand(m_tempItem, &m_items);
            m_undoStack.push(cmd);
            updateUndoRedoState();
            m_tempItem = nullptr;
        }
        m_drawing = false;
        break;
    }
    case Arrow: {
        if (m_drawing && m_tempItem) {
            auto* ai = static_cast<ArrowItem*>(m_tempItem);
            // Only add if the arrow has meaningful length
            if (QLineF(ai->start, ai->end).length() > 3.0) {
                auto* cmd = new AddItemCommand(m_tempItem, &m_items);
                m_undoStack.push(cmd);
                updateUndoRedoState();
                m_tempItem = nullptr;
            } else {
                delete m_tempItem;
                m_tempItem = nullptr;
            }
        }
        m_drawing = false;
        break;
    }
    case Text:
        break;
    }

    viewport()->update();
}
