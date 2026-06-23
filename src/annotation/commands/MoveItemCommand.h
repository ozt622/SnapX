#ifndef MOVEITEMCOMMAND_H
#define MOVEITEMCOMMAND_H

#include <QUndoCommand>
#include <QPointF>

class AnnotationItem;

class MoveItemCommand : public QUndoCommand {
public:
    MoveItemCommand(AnnotationItem* item, const QPointF& oldPos,
                    const QPointF& newPos, QUndoCommand* parent = nullptr);
    ~MoveItemCommand() override;

    void undo() override;
    void redo() override;

private:
    AnnotationItem* m_item;
    QPointF m_delta;
};

#endif // MOVEITEMCOMMAND_H
