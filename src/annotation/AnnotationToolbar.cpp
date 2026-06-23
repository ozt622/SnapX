#include "AnnotationToolbar.h"

#include <QHBoxLayout>
#include <QToolButton>
#include <QButtonGroup>
#include <QSpinBox>
#include <QPushButton>
#include <QColorDialog>
#include <QStyle>
#include <QLabel>

AnnotationToolbar::AnnotationToolbar(QWidget* parent)
    : QWidget(parent)
{
    auto* layout = new QHBoxLayout(this);
    layout->setContentsMargins(4, 4, 4, 4);
    layout->setSpacing(4);

    // Tool button group
    m_toolGroup = new QButtonGroup(this);
    m_toolGroup->setExclusive(true);

    QToolButton* selectBtn = createToolButton(Select, tr("Select"),
                                               QStyle::SP_ArrowRight);
    QToolButton* rectBtn = createToolButton(Rect, tr("Rectangle"),
                                             QStyle::SP_TitleBarNormalButton);
    QToolButton* ellipseBtn = createToolButton(Ellipse, tr("Ellipse"),
                                                QStyle::SP_MessageBoxQuestion);
    QToolButton* arrowBtn = createToolButton(Arrow, tr("Arrow"),
                                              QStyle::SP_ArrowForward);
    QToolButton* penBtn = createToolButton(Pen, tr("Pen"),
                                            QStyle::SP_FileDialogContentsView);
    QToolButton* textBtn = createToolButton(Text, tr("Text"),
                                             QStyle::SP_FileDialogDetailedView);

    layout->addWidget(selectBtn);
    layout->addWidget(rectBtn);
    layout->addWidget(ellipseBtn);
    layout->addWidget(arrowBtn);
    layout->addWidget(penBtn);
    layout->addWidget(textBtn);

    // Separator
    layout->addSpacing(8);

    // Color button
    m_colorButton = new QToolButton(this);
    m_colorButton->setToolTip(tr("Color"));
    m_colorButton->setAutoRaise(true);
    updateColorIcon();
    connect(m_colorButton, &QToolButton::clicked, this, [this]() {
        QColor c = QColorDialog::getColor(m_currentColor, this, tr("Select Color"));
        if (c.isValid()) {
            setColor(c);
            emit colorChanged(c);
        }
    });
    layout->addWidget(m_colorButton);

    // Width spinbox
    auto* widthLabel = new QLabel(tr("W:"), this);
    layout->addWidget(widthLabel);

    m_widthSpin = new QSpinBox(this);
    m_widthSpin->setRange(1, 20);
    m_widthSpin->setValue(m_currentWidth);
    m_widthSpin->setFixedWidth(50);
    connect(m_widthSpin, QOverload<int>::of(&QSpinBox::valueChanged),
            this, [this](int w) {
                m_currentWidth = w;
                emit widthChanged(w);
            });
    layout->addWidget(m_widthSpin);

    // Separator
    layout->addSpacing(8);

    // Undo / Redo
    m_undoBtn = new QPushButton(this);
    m_undoBtn->setIcon(style()->standardIcon(QStyle::SP_ArrowBack));
    m_undoBtn->setToolTip(tr("Undo"));
    m_undoBtn->setFixedSize(28, 28);
    connect(m_undoBtn, &QPushButton::clicked, this, &AnnotationToolbar::undoRequested);
    layout->addWidget(m_undoBtn);

    m_redoBtn = new QPushButton(this);
    m_redoBtn->setIcon(style()->standardIcon(QStyle::SP_ArrowForward));
    m_redoBtn->setToolTip(tr("Redo"));
    m_redoBtn->setFixedSize(28, 28);
    connect(m_redoBtn, &QPushButton::clicked, this, &AnnotationToolbar::redoRequested);
    layout->addWidget(m_redoBtn);

    // Spacer
    layout->addStretch();

    // Done / Cancel
    m_cancelBtn = new QPushButton(tr("Cancel"), this);
    connect(m_cancelBtn, &QPushButton::clicked, this, &AnnotationToolbar::cancelledRequested);
    layout->addWidget(m_cancelBtn);

    m_doneBtn = new QPushButton(tr("Done"), this);
    m_doneBtn->setDefault(true);
    connect(m_doneBtn, &QPushButton::clicked, this, &AnnotationToolbar::doneRequested);
    layout->addWidget(m_doneBtn);

    // Select the first tool by default
    selectBtn->setChecked(true);
}

QToolButton* AnnotationToolbar::createToolButton(Tool tool, const QString& tooltip,
                                                   QStyle::StandardPixmap icon)
{
    auto* btn = new QToolButton(this);
    btn->setCheckable(true);
    btn->setToolTip(tooltip);
    btn->setIcon(style()->standardIcon(icon));
    btn->setAutoRaise(true);
    btn->setFixedSize(32, 32);
    btn->setIconSize(QSize(20, 20));

    m_toolGroup->addButton(btn, static_cast<int>(tool));

    connect(btn, &QToolButton::clicked, this, [this, tool]() {
        m_currentTool = tool;
        emit toolChanged(static_cast<int>(tool));
    });

    return btn;
}

void AnnotationToolbar::setCurrentTool(Tool tool)
{
    m_currentTool = tool;
    QAbstractButton* btn = m_toolGroup->button(static_cast<int>(tool));
    if (btn)
        btn->setChecked(true);
}

void AnnotationToolbar::setColor(const QColor& color)
{
    m_currentColor = color;
    updateColorIcon();
}

void AnnotationToolbar::updateColorIcon()
{
    QPixmap px(20, 20);
    px.fill(m_currentColor);
    m_colorButton->setIcon(QIcon(px));
}

void AnnotationToolbar::setWidth(int width)
{
    m_currentWidth = width;
    m_widthSpin->blockSignals(true);
    m_widthSpin->setValue(width);
    m_widthSpin->blockSignals(false);
}
