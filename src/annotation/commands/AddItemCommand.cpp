#include "AddItemCommand.h"
#include "../items/AnnotationItem.h"

AddItemCommand::AddItemCommand(AnnotationItem* item, QList<AnnotationItem*>* list,
                               QUndoCommand* parent)
    : QUndoCommand(parent), m_item(item), m_list(list)
{
}

AddItemCommand::~AddItemCommand()
{
    if (m_owned)
        delete m_item;
}

void AddItemCommand::undo()
{
    if (m_item && m_list) {
        m_list->removeOne(m_item);
        m_owned = true;
    }
}

void AddItemCommand::redo()
{
    if (m_item && m_list) {
        m_list->append(m_item);
        m_owned = false;
    }
}
