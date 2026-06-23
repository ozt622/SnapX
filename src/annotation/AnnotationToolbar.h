#ifndef ANNOTATIONTOOLBAR_H
#define ANNOTATIONTOOLBAR_H

#include <QWidget>
#include <QColor>
#include <QStyle>

class QToolButton;
class QButtonGroup;
class QSpinBox;
class QPushButton;

class AnnotationToolbar : public QWidget {
    Q_OBJECT
public:
    enum Tool {
        Select = 0,
        Rect,
        Ellipse,
        Arrow,
        Pen,
        Text
    };

    explicit AnnotationToolbar(QWidget* parent = nullptr);

    void setCurrentTool(Tool tool);
    Tool currentTool() const { return m_currentTool; }
    void setColor(const QColor& color);
    QColor color() const { return m_currentColor; }
    void setWidth(int width);
    int width() const { return m_currentWidth; }

signals:
    void toolChanged(int tool);
    void colorChanged(const QColor& color);
    void widthChanged(int width);
    void undoRequested();
    void redoRequested();
    void doneRequested();
    void cancelledRequested();

private:
    QToolButton* createToolButton(Tool tool, const QString& tooltip,
                                   QStyle::StandardPixmap icon);
    void updateColorIcon();

    Tool m_currentTool = Select;
    QColor m_currentColor = Qt::red;
    int m_currentWidth = 2;

    QButtonGroup* m_toolGroup = nullptr;
    QToolButton* m_colorButton = nullptr;
    QSpinBox* m_widthSpin = nullptr;
    QPushButton* m_undoBtn = nullptr;
    QPushButton* m_redoBtn = nullptr;
    QPushButton* m_doneBtn = nullptr;
    QPushButton* m_cancelBtn = nullptr;
};

#endif // ANNOTATIONTOOLBAR_H
