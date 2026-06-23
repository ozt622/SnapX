#ifndef ADDITEMCOMMAND_H
#define ADDITEMCOMMAND_H

#include <QUndoCommand>
#include <QList>

class AnnotationItem;

class AddItemCommand : public QUndoCommand {
public:
    AddItemCommand(AnnotationItem* item, QList<AnnotationItem*>* list,
                   QUndoCommand* parent = nullptr);
    ~AddItemCommand() override;

    void undo() override;
    void redo() override;

private:
    AnnotationItem* m_item = nullptr;
    QList<AnnotationItem*>* m_list = nullptr;
    bool m_owned = true;
};

#endif // ADDITEMCOMMAND_H
