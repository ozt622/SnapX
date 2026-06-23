#include "CaptureToolbar.h"
#include <QHBoxLayout>
#include <QApplication>
#include <QScreen>
#include <QStyle>
#include <QCursor>

CaptureToolbar::CaptureToolbar(QWidget* parent)
    : QWidget(parent)
{
    setWindowFlags(Qt::Tool | Qt::FramelessWindowHint | Qt::WindowStaysOnTopHint);
    setAttribute(Qt::WA_ShowWithoutActivating);
    setStyleSheet(
        "CaptureToolbar {"
        "  background: rgba(22, 22, 42, 240);"
        "  border: 1px solid rgba(99, 102, 241, 0.2);"
        "  border-radius: 10px;"
        "}"
        "QPushButton {"
        "  background: transparent;"
        "  color: #c0c0d8;"
        "  border: none;"
        "  padding: 8px 16px;"
        "  font-size: 13px;"
        "  font-weight: 500;"
        "  border-radius: 7px;"
        "}"
        "QPushButton:hover {"
        "  background: rgba(99, 102, 241, 0.15);"
        "  color: #e8e8f8;"
        "}"
        "QPushButton:pressed {"
        "  background: rgba(99, 102, 241, 0.25);"
        "}"
        "QPushButton#closeBtn {"
        "  color: #f87171;"
        "  font-weight: 700;"
        "  font-size: 15px;"
        "  padding: 6px 12px;"
        "}"
        "QPushButton#closeBtn:hover {"
        "  background: rgba(248, 113, 113, 0.15);"
        "  color: #fca5a5;"
        "}"
    );

    auto* layout = new QHBoxLayout(this);
    layout->setContentsMargins(6, 4, 6, 4);
    layout->setSpacing(2);

    m_annotateBtn = new QPushButton("标注", this);
    m_pinBtn      = new QPushButton("贴图", this);
    m_ocrBtn      = new QPushButton("OCR", this);
    m_copyBtn     = new QPushButton("复制", this);
    m_saveBtn     = new QPushButton("保存", this);
    m_closeBtn    = new QPushButton("✕", this);
    m_closeBtn->setObjectName("closeBtn");

    layout->addWidget(m_annotateBtn);
    layout->addWidget(m_pinBtn);
    layout->addWidget(m_ocrBtn);
    layout->addWidget(m_copyBtn);
    layout->addWidget(m_saveBtn);
    layout->addSpacing(8);
    layout->addWidget(m_closeBtn);

    // Connections
    connect(m_annotateBtn, &QPushButton::clicked, this, &CaptureToolbar::annotateRequested);
    connect(m_pinBtn,      &QPushButton::clicked, this, &CaptureToolbar::pinRequested);
    connect(m_ocrBtn,      &QPushButton::clicked, this, &CaptureToolbar::ocrRequested);
    connect(m_copyBtn,     &QPushButton::clicked, this, &CaptureToolbar::copyRequested);
    connect(m_saveBtn,     &QPushButton::clicked, this, &CaptureToolbar::saveRequested);
    connect(m_closeBtn,    &QPushButton::clicked, this, &QWidget::close);
}

void CaptureToolbar::showNear(const QRect& targetRect)
{
    adjustSize();

    int tx = 0, ty = 0;

    if (!targetRect.isNull() && !targetRect.isEmpty()) {
        // 出现在选区下方，如果超出屏幕则放在上方
        tx = targetRect.center().x() - width() / 2;
        ty = targetRect.bottom() + 10;

        QScreen* screen = QGuiApplication::screenAt(targetRect.center());
        if (screen) {
            QRect avail = screen->availableGeometry();
            // 如果下方不够放，放在选区上方
            if (ty + height() > avail.bottom()) {
                ty = targetRect.top() - height() - 10;
            }
            // 确保不超出屏幕左右
            if (tx < avail.left()) tx = avail.left() + 5;
            if (tx + width() > avail.right()) tx = avail.right() - width() - 5;
            // 确保不超出屏幕顶部
            if (ty < avail.top()) ty = avail.top() + 5;
        }
    } else {
        // 兜底：屏幕底部居中
        QScreen* screen = QGuiApplication::primaryScreen();
        if (screen) {
            QRect avail = screen->availableGeometry();
            tx = (avail.width() - width()) / 2;
            ty = avail.height() - height() - 60;
        }
    }

    move(tx, ty);
    show();
    activateWindow();
    raise();
}
