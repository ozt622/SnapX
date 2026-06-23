#include "MoveItemCommand.h"
#include "../items/AnnotationItem.h"

MoveItemCommand::MoveItemCommand(AnnotationItem* item, const QPointF& oldPos,
                                 const QPointF& newPos, QUndoCommand* parent)
    : QUndoCommand(parent), m_item(item), m_delta(newPos - oldPos)
{
}

MoveItemCommand::~MoveItemCommand()
{
}

void MoveItemCommand::undo()
{
    if (m_item)
        m_item->moveBy(-m_delta);
}

void MoveItemCommand::redo()
{
    if (m_item)
        m_item->moveBy(m_delta);
}
