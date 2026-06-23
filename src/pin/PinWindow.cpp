#include "PinWindow.h"
#include <QPainter>
#include <QPainterPath>
#include <QMouseEvent>
#include <QWheelEvent>
#include <QMenu>
#include <QAction>
#include <QApplication>
#include <QClipboard>
#include <QFileDialog>
#include <QTimer>
#include <QEvent>
#include <QHBoxLayout>
#include <QVBoxLayout>
#include <windows.h>
#include <QKeyEvent>
#include <QCloseEvent>
#include <QTextEdit>
#include <QStyle>
#include <QStandardPaths>
#include <QDateTime>
#include <cmath>
#include "Logger.h"

PinWindow::PinWindow(const QPixmap& pixmap, QWidget* parent)
    : QWidget(parent)
    , m_pixmap(pixmap)
    , m_highlighted(true)
{
    pinLog("=== PinWindow CONSTRUCTOR ===");
    setWindowFlags(Qt::FramelessWindowHint | Qt::WindowStaysOnTopHint | Qt::Tool);
    setAttribute(Qt::WA_TranslucentBackground);
    setAttribute(Qt::WA_DeleteOnClose);
    setAttribute(Qt::WA_ShowWithoutActivating, false);
    setFocusPolicy(Qt::StrongFocus);
    setMouseTracking(true);

    createToolbar();

    // OCR 结果面板
    m_ocrPanel = new QWidget(this);
    m_ocrPanel->setObjectName("ocrPanel");
    m_ocrPanel->setStyleSheet(
        "QWidget#ocrPanel {"
        "  background: rgba(18, 18, 42, 235);"
        "  border: 1px solid rgba(99, 102, 241, 0.25);"
        "  border-radius: 8px;"
        "}"
        "QLabel { color: #d0d0e0; font-size: 12px; background: transparent; }"
        "QPushButton {"
        "  background: transparent; color: #b0b0c8; border: none;"
        "  padding: 5px 12px; font-size: 12px; border-radius: 5px; font-weight: 500;"
        "}"
        "QPushButton:hover {"
        "  background: rgba(99, 102, 241, 0.15); color: #e8e8f8;"
        "}");
    m_ocrPanel->setVisible(false);

    auto* ocrLayout = new QVBoxLayout(m_ocrPanel);
    ocrLayout->setContentsMargins(6, 4, 6, 4);
    ocrLayout->setSpacing(2);

    auto* ocrHeaderRow = new QHBoxLayout();
    m_ocrTimeLabel = new QLabel(m_ocrPanel);
    m_ocrTimeLabel->setStyleSheet("color: #8888a8; font-size: 11px;");
    ocrHeaderRow->addWidget(m_ocrTimeLabel);
    ocrHeaderRow->addStretch();

    m_ocrCopyBtn = new QPushButton("复制", m_ocrPanel);
    m_ocrCloseBtn = new QPushButton("关闭", m_ocrPanel);
    ocrHeaderRow->addWidget(m_ocrCopyBtn);
    ocrHeaderRow->addWidget(m_ocrCloseBtn);
    ocrLayout->addLayout(ocrHeaderRow);

    m_ocrTextLabel = new QLabel(m_ocrPanel);
    m_ocrTextLabel->setWordWrap(true);
    m_ocrTextLabel->setTextInteractionFlags(Qt::TextSelectableByMouse);
    m_ocrTextLabel->setStyleSheet("color: #e8e8f8; font-size: 13px; padding: 4px 0;");
    ocrLayout->addWidget(m_ocrTextLabel);

    // 翻译结果分隔线 + 标签
    m_translateLabel = new QLabel(m_ocrPanel);
    m_translateLabel->setWordWrap(true);
    m_translateLabel->setTextInteractionFlags(Qt::TextSelectableByMouse);
    m_translateLabel->setStyleSheet("color: #a78bfa; font-size: 13px; padding: 4px 0 2px 0;");
    m_translateLabel->setVisible(false);
    ocrLayout->addWidget(m_translateLabel);

    connect(m_ocrCopyBtn, &QPushButton::clicked, this, [this]() {
        if (!m_ocrFullText.isEmpty()) {
            QApplication::clipboard()->setText(m_ocrFullText);
        }
    });
    connect(m_ocrCloseBtn, &QPushButton::clicked, this, &PinWindow::hideOCRResult);

    QSize ps = pixmapLogicalSize();
    resize(ps.width(), ps.height() + kToolbarHeight);

    layoutToolbar();
}

void PinWindow::createToolbar()
{
    // 样式
    const QString btnStyle =
        "QPushButton {"
        "  background: transparent; color: #c0c0d8; border: none; padding: 5px 10px;"
        "  font-size: 12px; border-radius: 5px; font-weight: 500;"
        "}"
        "QPushButton:hover { background: rgba(99,102,241,40); color: #e8e8f8; }"
        "QPushButton:pressed { background: rgba(99,102,241,80); }"
        "QPushButton[active=\"true\"] {"
        "  background: qlineargradient(x1:0,y1:0,x2:1,y2:1,"
        "    stop:0 rgba(99,102,241,180), stop:1 rgba(139,92,246,180));"
        "  color: #fff; font-weight: 600;"
        "}";

    // ─── 主工具栏 ───
    m_toolbar = new QWidget(this);
    m_toolbar->setObjectName("pinToolbar");
    m_toolbar->setStyleSheet(
        "QWidget#pinToolbar { background: rgba(18,18,42,220);"
        "  border: 1px solid rgba(99,102,241,0.25); border-radius: 8px; }" + btnStyle);

    auto* layout = new QHBoxLayout(m_toolbar);
    layout->setContentsMargins(4, 0, 4, 0);
    layout->setSpacing(2);

    m_btnAnnotate  = new QPushButton("标注");
    m_btnOCR       = new QPushButton("OCR");
    m_btnTranslate = new QPushButton("翻译");
    m_btnCopy      = new QPushButton("复制");
    m_btnSave      = new QPushButton("保存");
    m_btnClose     = new QPushButton("关闭");

    layout->addWidget(m_btnAnnotate);
    layout->addWidget(m_btnOCR);
    layout->addWidget(m_btnTranslate);
    layout->addWidget(m_btnCopy);
    layout->addWidget(m_btnSave);
    layout->addWidget(m_btnClose);

    // ─── 标注子工具栏 ───
    m_subToolbar = new QWidget(this);
    m_subToolbar->setObjectName("subToolbar");
    m_subToolbar->setStyleSheet(
        "QWidget#subToolbar { background: rgba(18,18,42,230);"
        "  border: 1px solid rgba(99,102,241,0.25); border-radius: 8px; }"
        "QPushButton {"
        "  background: transparent; color: #c0c0d8; border: none; padding: 4px 12px;"
        "  font-size: 12px; border-radius: 5px; font-weight: 500;"
        "}"
        "QPushButton:hover { background: rgba(99,102,241,40); color: #e8e8f8; }"
        "QPushButton:pressed { background: rgba(99,102,241,80); }"
        "QPushButton[active=\"true\"] {"
        "  background: qlineargradient(x1:0,y1:0,x2:1,y2:1,"
        "    stop:0 rgba(99,102,241,180), stop:1 rgba(139,92,246,180));"
        "  color: #fff; font-weight: 600;"
        "}");
    m_subToolbar->setVisible(false);

    auto* subLayout = new QHBoxLayout(m_subToolbar);
    subLayout->setContentsMargins(4, 0, 4, 0);
    subLayout->setSpacing(2);

    m_btnArrow  = new QPushButton("箭头");
    m_btnBrush  = new QPushButton("画笔");
    m_btnMosaic = new QPushButton("马赛克");
    m_btnText   = new QPushButton("文字");

    subLayout->addWidget(m_btnArrow);
    subLayout->addWidget(m_btnBrush);
    subLayout->addWidget(m_btnMosaic);
    subLayout->addWidget(m_btnText);

    // 连接
    connect(m_btnAnnotate,  &QPushButton::clicked, this, [this]() { setAnnotating(!m_annotating); });
    connect(m_btnArrow,     &QPushButton::clicked, this, [this]() { selectAnnotTool(Arrow); });
    connect(m_btnBrush,     &QPushButton::clicked, this, [this]() { selectAnnotTool(Brush); });
    connect(m_btnMosaic,    &QPushButton::clicked, this, [this]() { selectAnnotTool(Mosaic); });
    connect(m_btnText,      &QPushButton::clicked, this, [this]() { selectAnnotTool(Text); });

    connect(m_btnOCR,       &QPushButton::clicked, this, [this]() { emit ocrRequested(m_pixmap); });
    connect(m_btnTranslate, &QPushButton::clicked, this, &PinWindow::translateRequested);
    connect(m_btnCopy,      &QPushButton::clicked, this, &PinWindow::copyRequested);
    connect(m_btnSave,      &QPushButton::clicked, this, &PinWindow::doSave);
    connect(m_btnClose,     &QPushButton::clicked, this, &QWidget::close);
}

void PinWindow::layoutToolbar()
{
    QSize ps = pixmapLogicalSize();
    int w = ps.width();
    int total = ps.height();
    // OCR 面板（在图片和工具栏之间）
    if (m_ocrPanel && m_ocrPanel->isVisible()) {
        int ocrH = qBound(60,
            (m_ocrTextLabel ? m_ocrTextLabel->sizeHint().height() : 0)
            + (m_translateLabel && m_translateLabel->isVisible() ? m_translateLabel->sizeHint().height() + 6 : 0)
            + 40, 300);
        m_ocrPanel->setGeometry(2, total + 2, w - 4, ocrH);
        total += ocrH + 2;
    }
    // 子工具栏
    if (m_annotating) {
        m_subToolbar->setGeometry(2, total, w - 4, kSubToolbarHeight);
        total += kSubToolbarHeight + 2;
    }
    m_toolbar->setGeometry(2, total + 2, w - 4, kToolbarHeight);
}

int PinWindow::bottomExtrasHeight() const
{
    int h = kToolbarHeight + 2;
    if (m_annotating) h += kSubToolbarHeight + 2;
    if (m_ocrPanel && m_ocrPanel->isVisible()) {
        int ocrH = qBound(60,
            (m_ocrTextLabel ? m_ocrTextLabel->sizeHint().height() : 0)
            + (m_translateLabel && m_translateLabel->isVisible() ? m_translateLabel->sizeHint().height() + 6 : 0)
            + 40, 300);
        h += ocrH + 2;
    }
    return h;
}

void PinWindow::setAnnotating(bool on)
{
    pinLog(QString("setAnnotating(%1)").arg(on ? "ON" : "OFF"));
    m_annotating = on;
    m_drawingStroke = false;

    if (on) {
        m_annotTool = None;  // 进入标注模式但未选工具
        m_btnAnnotate->setProperty("active", true);
        m_btnAnnotate->style()->unpolish(m_btnAnnotate);
        m_btnAnnotate->style()->polish(m_btnAnnotate);

        // 清除子按钮 active 状态
        for (auto* btn : {m_btnArrow, m_btnBrush, m_btnMosaic, m_btnText}) {
            btn->setProperty("active", false);
            btn->style()->unpolish(btn);
            btn->style()->polish(btn);
        }

        m_subToolbar->setVisible(true);
        setCursor(Qt::ArrowCursor); // 工具未选时保持箭头
    } else {
        m_annotTool = None;
        m_btnAnnotate->setProperty("active", false);
        m_btnAnnotate->style()->unpolish(m_btnAnnotate);
        m_btnAnnotate->style()->polish(m_btnAnnotate);
        m_subToolbar->setVisible(false);
        setCursor(Qt::ArrowCursor);
        commitText();  // 退出标注时销毁空文字框
    }

    // 重新计算窗口大小
    QSize ps = pixmapLogicalSize();
    resize(ps.width(), ps.height() + bottomExtrasHeight());
    layoutToolbar();
    update();
}

void PinWindow::selectAnnotTool(AnnotTool tool)
{
    // 切换工具时先提交/销毁当前文字框
    if (m_annotTool == Text) commitText();

    m_annotTool = tool;
    setCursor(tool != None ? Qt::CrossCursor : Qt::ArrowCursor);

    // 高亮选中的工具按钮
    for (auto* btn : {m_btnArrow, m_btnBrush, m_btnMosaic, m_btnText}) {
        btn->setProperty("active", false);
        btn->style()->unpolish(btn);
        btn->style()->polish(btn);
    }
    QPushButton* active = nullptr;
    switch (tool) {
    case Arrow:  active = m_btnArrow;  break;
    case Brush:  active = m_btnBrush;  break;
    case Mosaic: active = m_btnMosaic; break;
    case Text:   active = m_btnText;   break;
    default: break;
    }
    if (active) {
        active->setProperty("active", true);
        active->style()->unpolish(active);
        active->style()->polish(active);
    }
}

QSize PinWindow::pixmapLogicalSize() const
{
    QSize s = m_pixmap.size();
    qreal dpr = m_pixmap.devicePixelRatio();
    if (dpr > 0) s /= dpr;
    return s * m_scaleFactor;
}

QRect PinWindow::imageRect() const
{
    QSize logicalSize = m_pixmap.size();
    qreal dpr = m_pixmap.devicePixelRatio();
    if (dpr > 0) logicalSize /= dpr;

    QSize scaledSize = logicalSize * m_scaleFactor;
    return QRect((width() - scaledSize.width()) / 2, 0,
                 scaledSize.width(), scaledSize.height());
}

QPointF PinWindow::widgetToImage(const QPoint& widgetPos) const
{
    QRect ir = imageRect();
    // 转为单位逻辑坐标（0..logicalSize），不受缩放影响
    QPointF raw = QPointF(widgetPos) - ir.topLeft();
    if (m_scaleFactor > 0) raw /= m_scaleFactor;
    return raw;
}

QPointF PinWindow::imageToPixmap(const QPointF& imagePos) const
{
    // 将单位逻辑图像坐标转换为物理 pixmap 坐标
    QSize phys = m_pixmap.size();
    QSize logical = phys;
    qreal dpr = m_pixmap.devicePixelRatio();
    if (dpr > 0) logical /= dpr;

    qreal sx = (logical.width() > 0)  ? (qreal)phys.width()  / logical.width()  : 1.0;
    qreal sy = (logical.height() > 0) ? (qreal)phys.height() / logical.height() : 1.0;
    return QPointF(imagePos.x() * sx, imagePos.y() * sy);
}

void PinWindow::setPixmap(const QPixmap& pixmap)
{
    m_pixmap = pixmap;
    m_strokes.clear();
    m_annotating = false;
    m_annotTool = None;
    m_drawingStroke = false;
    hideOCRResult();
    update();
}

void PinWindow::setOpacity(qreal opacity)
{
    setWindowOpacity(qBound(0.1, opacity, 1.0));
}

void PinWindow::updateHighlight(bool on)
{
    if (m_highlighted == on && m_toolbar && m_toolbar->isVisible() == on) {
        return;  // 避免冗余操作导致重复 paint 事件
    }
    pinLog(QString("updateHighlight: %1 -> %2").arg(m_highlighted).arg(on));
    m_highlighted = on;
    if (m_toolbar) m_toolbar->setVisible(on);
    if (m_subToolbar) m_subToolbar->setVisible(on && m_annotating);
    update();
}

// ─── 绘制 ───

void PinWindow::paintAnnotations(QPainter& painter)
{
    QRect ir = imageRect();

    auto toWidget = [&](const QPointF& ip) -> QPointF {
        return QPointF(ir.left() + ip.x() * m_scaleFactor,
                       ir.top()  + ip.y() * m_scaleFactor);
    };

    bool hasAnnotations = !m_strokes.isEmpty();
    if (hasAnnotations) {
        for (const auto& s : m_strokes) {
            QPen pen(s.color, s.width * m_scaleFactor);
            painter.setPen(pen);

            switch (s.type) {
            case Arrow: {
                QPointF a = toWidget(s.p1);
                QPointF b = toWidget(s.p2);
                painter.drawLine(QLineF(a, b));
                double angle = std::atan2(b.y() - a.y(), b.x() - a.x());
                double headLen = 12.0 * m_scaleFactor;
                QPointF h1(b.x() - headLen * std::cos(angle - 0.5),
                           b.y() - headLen * std::sin(angle - 0.5));
                QPointF h2(b.x() - headLen * std::cos(angle + 0.5),
                           b.y() - headLen * std::sin(angle + 0.5));
                painter.setBrush(s.color);
                painter.drawPolygon(QPolygonF{b, h1, h2});
                painter.setBrush(Qt::NoBrush);
                break;
            }
            case Brush: {
                if (s.points.size() < 2) break;
                QPainterPath path;
                path.moveTo(toWidget(s.points[0]));
                for (int i = 1; i < s.points.size(); ++i)
                    path.lineTo(toWidget(s.points[i]));
                painter.drawPath(path);
                break;
            }
            case Text: {
                QFont font;
                font.setPointSizeF(s.fontSize * m_scaleFactor);
                painter.setFont(font);
                painter.setPen(s.color);
                painter.drawText(toWidget(s.textPos), s.text);
                break;
            }
            case Mosaic:
            case None:
                break;
            }
        }
    }

    // 正在绘制的 stroke（虚线预览）
    if (m_drawingStroke && m_annotTool != None) {
        QPen pen(m_currentStroke.color, m_currentStroke.width * m_scaleFactor, Qt::DashLine);
        painter.setPen(pen);

        switch (m_annotTool) {
        case Arrow: {
            painter.drawLine(QLineF(toWidget(m_currentStroke.p1),
                                    toWidget(m_currentStroke.p2)));
            break;
        }
        case Brush: {
            if (m_currentStroke.points.size() < 2) break;
            QPainterPath path;
            path.moveTo(toWidget(m_currentStroke.points[0]));
            for (int i = 1; i < m_currentStroke.points.size(); ++i)
                path.lineTo(toWidget(m_currentStroke.points[i]));
            painter.drawPath(path);
            break;
        }
        case Mosaic: {
            QPointF a = toWidget(m_currentStroke.p1);
            QPointF b = toWidget(m_currentStroke.p2);
            painter.drawRect(QRectF(a, b).normalized());
            break;
        }
        case Text:
        case None:
            break;
        }
    }
}

void PinWindow::paintEvent(QPaintEvent*)
{
    QPainter painter(this);
    painter.setRenderHint(QPainter::SmoothPixmapTransform);

    if (m_pixmap.isNull()) return;

    QRect ir = imageRect();
    painter.drawPixmap(ir, m_pixmap);

    paintAnnotations(painter);

    if (m_highlighted) {
        // 现代渐变边框：靛蓝→紫罗兰→玫瑰粉
        QColor c1(99, 102, 241);   // indigo
        QColor c2(139, 92, 246);   // violet
        QColor c3(244, 114, 182);  // rose-pink
        const QRect& r = ir;
        const int bw = 2;

        QLinearGradient gTop(r.topLeft(), r.topRight());
        gTop.setColorAt(0.0, c1); gTop.setColorAt(0.5, c2); gTop.setColorAt(1.0, c3);
        painter.setPen(QPen(QBrush(gTop), bw));
        painter.drawLine(r.topLeft(), r.topRight());

        QLinearGradient gRight(r.topRight(), r.bottomRight());
        gRight.setColorAt(0.0, c3); gRight.setColorAt(1.0, QColor(168, 85, 247));
        painter.setPen(QPen(QBrush(gRight), bw));
        painter.drawLine(r.topRight(), r.bottomRight());

        QLinearGradient gBottom(r.bottomRight(), r.bottomLeft());
        gBottom.setColorAt(0.0, QColor(168, 85, 247)); gBottom.setColorAt(1.0, c1);
        painter.setPen(QPen(QBrush(gBottom), bw));
        painter.drawLine(r.bottomRight(), r.bottomLeft());

        QLinearGradient gLeft(r.bottomLeft(), r.topLeft());
        gLeft.setColorAt(0.0, c1); gLeft.setColorAt(1.0, c2);
        painter.setPen(QPen(QBrush(gLeft), bw));
        painter.drawLine(r.bottomLeft(), r.topLeft());
    }
}

// ─── 鼠标事件 ───

void PinWindow::mousePressEvent(QMouseEvent* event)
{
    if (event->button() == Qt::LeftButton) {
        if (m_annotating && m_annotTool != None) {
            m_drawingStroke = true;
            m_currentStroke = AnnotStroke{};
            m_currentStroke.type = m_annotTool;
            m_currentStroke.color = Qt::red;
            m_currentStroke.width = 3;

            QPointF ip = widgetToImage(event->pos());
            m_currentStroke.p1 = QPointF(ip);
            m_currentStroke.p2 = QPointF(ip);

            if (m_annotTool == Brush) {
                m_currentStroke.points.append(QPointF(ip));
            } else if (m_annotTool == Text) {
                // 内联文字输入：在该位置创建 QTextEdit
                if (m_textEdit) {
                    commitText();
                }
                QRect ir = imageRect();
                m_textEdit = new QTextEdit(this);
                m_textEdit->setPlaceholderText("输入文字...");
                m_textEdit->setStyleSheet(
                    "QTextEdit {"
                    "  background: rgba(18,18,42,180);"
                    "  color: #f87171;"
                    "  border: 1px dashed rgba(248,113,113,160);"
                    "  border-radius: 6px;"
                    "  font-size: 16px;"
                    "  padding: 6px;"
                    "  selection-background-color: rgba(99,102,241,100);"
                    "}");
                m_textEdit->setGeometry(ir.left() + ip.x() * m_scaleFactor, ir.top() + ip.y() * m_scaleFactor - 12,
                                        120, 80);
                m_textEdit->show();
                m_textEdit->setFocus();

                connect(m_textEdit, &QTextEdit::destroyed, this, [this]() {
                    m_textEdit = nullptr;
                });
                m_textEdit->installEventFilter(this);
            }
            update();
            return;
        }

        m_dragStartPos = event->globalPosition().toPoint() - frameGeometry().topLeft();
        updateHighlight(true);
        setFocus();
        activateWindow();
        raise();
    }
}

void PinWindow::mouseMoveEvent(QMouseEvent* event)
{
    if (m_drawingStroke && m_annotating) {
        QPointF ip = widgetToImage(event->pos());
        m_currentStroke.p2 = QPointF(ip);

        if (m_annotTool == Brush) {
            m_currentStroke.points.append(QPointF(ip));
        }
        update();
        return;
    }

    if (event->buttons() & Qt::LeftButton) {
        move(event->globalPosition().toPoint() - m_dragStartPos);
    }
}

void PinWindow::mouseReleaseEvent(QMouseEvent* event)
{
    if (event->button() == Qt::LeftButton && m_drawingStroke && m_annotating) {
        m_drawingStroke = false;
        QPointF ip = widgetToImage(event->pos());
        m_currentStroke.p2 = QPointF(ip);

        if (m_annotTool == Mosaic) {
            applyMosaic(m_currentStroke.p1, m_currentStroke.p2);
        } else if (m_annotTool == Text) {
            // 文字通过内联输入，不在这里处理
        } else {
            m_strokes.append(m_currentStroke);
        }
        update();
    }
}

void PinWindow::mouseDoubleClickEvent(QMouseEvent*)
{
    pinLog("mouseDoubleClickEvent -> close()");
    close();
}

void PinWindow::wheelEvent(QWheelEvent* event)
{
    pinLog("wheelEvent");
    qreal delta = event->angleDelta().y() > 0 ? 0.1 : -0.1;
    m_scaleFactor = qBound(0.2, m_scaleFactor + delta, 5.0);

    QSize ps = pixmapLogicalSize();
    resize(ps.width(), ps.height() + bottomExtrasHeight());
    layoutToolbar();
    update();
}

void PinWindow::keyPressEvent(QKeyEvent* event)
{
    pinLog(QString("keyPressEvent key=%1 annotating=%2 saving=%3 modal=%4")
           .arg(event->key()).arg(m_annotating).arg(m_saving)
           .arg(QApplication::activeModalWidget() != nullptr));
    if (event->key() == Qt::Key_Escape) {
        // 如果有模态对话框（如保存文件对话框），忽略 Escape 防止误关闭贴图
        if (QApplication::activeModalWidget() != nullptr) {
            pinLog("keyPressEvent Escape IGNORED: modal dialog active");
            return;
        }
        if (m_saving) {
            pinLog("keyPressEvent Escape IGNORED: saving flag set");
            return;
        }
        if (m_annotating) {
            pinLog("keyPressEvent Escape -> setAnnotating(false)");
            setAnnotating(false);
            return;
        }
        pinLog("keyPressEvent Escape -> close()");
        close();
        return;
    }
    QWidget::keyPressEvent(event);
}

void PinWindow::focusOutEvent(QFocusEvent* event)
{
    pinLog("focusOutEvent ENTER");
    // 焦点转移到外部时隐藏工具栏，但保留标注模式状态
    QWidget* newFocus = QApplication::focusWidget();
    if (!newFocus || !isAncestorOf(newFocus)) {
        pinLog("focusOutEvent -> updateHighlight(false)");
        updateHighlight(false);
    }
    QWidget::focusOutEvent(event);
    pinLog("focusOutEvent EXIT");
}

void PinWindow::closeEvent(QCloseEvent* event)
{
    pinLog(QString("closeEvent FIRED m_saving=%1 m_postModal=%2")
           .arg(m_saving).arg(m_postModal));
    if (m_saving || m_postModal) {
        pinLog("closeEvent: IGNORED (saving or post-modal guard active)");
        event->ignore();
        return;
    }
    pinLog("closeEvent -> accepting close");
    QWidget::closeEvent(event);
    pinLog("closeEvent EXIT");
}

void PinWindow::timerEvent(QTimerEvent* event)
{
    if (event->timerId() == m_postModalTimerId) {
        killTimer(m_postModalTimerId);
        m_postModalTimerId = 0;
        m_postModal = false;
        pinLog("postModal guard OFF (timer)");
    }
    QWidget::timerEvent(event);
}

bool PinWindow::nativeEvent(const QByteArray& eventType, void* message, qintptr* result)
{
    if (eventType == "windows_generic_MSG") {
        MSG* msg = static_cast<MSG*>(message);
        if (msg->message == WM_CLOSE) {
            bool modalActive = QApplication::activeModalWidget() != nullptr;
            pinLog(QString("nativeEvent: WM_CLOSE received, m_saving=%1 m_postModal=%2 modalActive=%3")
                   .arg(m_saving).arg(m_postModal).arg(modalActive));
            if (m_saving || m_postModal || modalActive) {
                pinLog("nativeEvent: suppressing WM_CLOSE (saving/post-modal/modal-active guard)");
                *result = 0;
                return true;  // 阻止 WM_CLOSE 传递到 Qt
            }
        }
    }
    return QWidget::nativeEvent(eventType, message, result);
}

void PinWindow::contextMenuEvent(QContextMenuEvent* event)
{
    pinLog("contextMenuEvent ENTER");
    QMenu menu(this);

    QAction* copyAction = menu.addAction("复制到剪贴板");
    QAction* saveAction = menu.addAction("保存为图片");
    menu.addSeparator();
    QAction* closeAction = menu.addAction("关闭");

    QAction* selected = menu.exec(event->globalPos());
    if (selected == copyAction) {
        pinLog("contextMenu -> COPY");
        QPixmap combined = renderedPixmap();
        if (!combined.isNull()) {
            QApplication::clipboard()->setPixmap(combined);
        }
    } else if (selected == saveAction) {
        pinLog("contextMenu -> SAVE (scheduling via timer)");
        QTimer::singleShot(0, this, [this]() {
            pinLog("SAVE timer callback -> doSave()");
            doSave();
        });
    } else if (selected == closeAction) {
        pinLog("contextMenu -> CLOSE");
        close();
    } else {
        pinLog("contextMenu -> nothing selected");
    }
    pinLog("contextMenuEvent EXIT");
}

bool PinWindow::event(QEvent* event)
{
    if (event->type() == QEvent::Close) {
        pinLog("event: QEvent::Close RECEIVED");
    }
    if (event->type() == QEvent::WindowDeactivate || event->type() == QEvent::WindowActivate) {
        // 如果有其他模态对话框处于激活状态，忽略本窗口的激活/失活事件
        // 避免 WindowStaysOnTopHint 与模态对话框冲突导致 Z 序反复切换
        QWidget* modal = QApplication::activeModalWidget();
        if (modal && modal != this) {
            pinLog(QString("event %1 IGNORED: modal widget active (%2)")
                   .arg(event->type() == QEvent::WindowDeactivate ? "Deactivate" : "Activate")
                   .arg(reinterpret_cast<quintptr>(modal)));
            // 立即开启防护，防止此刻 WM_CLOSE 误杀
            // 不启动定时器，保持防护直到模态关闭
            if (!m_postModal) {
                m_postModal = true;
                pinLog("postModal guard ON (modal detected)");
            }
            // 杀死旧定时器（如果有），等到模态关闭后再启动保护定时器
            if (m_postModalTimerId != 0) {
                killTimer(m_postModalTimerId);
                m_postModalTimerId = 0;
            }
            return QWidget::event(event);
        }
        // 没有模态对话框 → 如果刚从模态恢复，启动短暂保护定时器
        if (event->type() == QEvent::WindowActivate && m_postModal && m_postModalTimerId == 0) {
            m_postModalTimerId = startTimer(500);
            pinLog("postModal grace timer started (500ms)");
        }
    }
    if (event->type() == QEvent::WindowDeactivate) {
        pinLog("event WindowDeactivate -> updateHighlight(false)");
        updateHighlight(false);
    } else if (event->type() == QEvent::WindowActivate) {
        pinLog("event WindowActivate -> updateHighlight(true)");
        updateHighlight(true);
    }
    return QWidget::event(event);
}

bool PinWindow::eventFilter(QObject* obj, QEvent* event)
{
    if (obj == m_textEdit && event->type() == QEvent::FocusOut) {
        // 仅当失去焦点的是当前文字框时才提交
        QTextEdit* editor = qobject_cast<QTextEdit*>(obj);
        if (editor && editor == m_textEdit) {
            commitText();
        }
    }
    return QWidget::eventFilter(obj, event);
}

void PinWindow::commitText()
{
    pinLog("commitText");
    if (!m_textEdit) return;

    QString txt = m_textEdit->toPlainText().trimmed();
    if (!txt.isEmpty()) {
        // 文字位置转图像坐标
        QRect ge = m_textEdit->geometry();
        QRect ir = imageRect();
        QPointF imagePos(ge.left() - ir.left(), ge.top() - ir.top() + 12);
        if (m_scaleFactor > 0) imagePos /= m_scaleFactor;

        AnnotStroke s;
        s.type = Text;
        s.color = Qt::red;
        s.text = txt;
        s.textPos = imagePos;
        s.fontSize = m_textEdit->font().pointSize();
        m_strokes.append(s);
    }

    m_textEdit->removeEventFilter(this);
    m_textEdit->deleteLater();
    m_textEdit = nullptr;
    update();
}

// ─── 马赛克 ───

void PinWindow::applyMosaic(const QPointF& p1, const QPointF& p2)
{
    // 将逻辑图像坐标 -> 物理像素坐标
    QPointF phys1 = imageToPixmap(p1);
    QPointF phys2 = imageToPixmap(p2);

    QRect r(QPoint((int)phys1.x(), (int)phys1.y()),
            QPoint((int)phys2.x(), (int)phys2.y()));
    QRect clamped = r.normalized().intersected(m_pixmap.rect());
    if (clamped.isEmpty()) return;

    QImage img = m_pixmap.toImage();
    const int blockSize = 6;

    for (int y = clamped.top(); y <= clamped.bottom(); y += blockSize) {
        for (int x = clamped.left(); x <= clamped.right(); x += blockSize) {
            int bw = qMin(blockSize, clamped.right() - x + 1);
            int bh = qMin(blockSize, clamped.bottom() - y + 1);

            qint64 rSum = 0, gSum = 0, bSum = 0;
            int count = 0;
            for (int dy = 0; dy < bh; ++dy) {
                for (int dx = 0; dx < bw; ++dx) {
                    QRgb pixel = img.pixel(x + dx, y + dy);
                    rSum += qRed(pixel);
                    gSum += qGreen(pixel);
                    bSum += qBlue(pixel);
                    ++count;
                }
            }
            if (count == 0) continue;
            QColor avg(rSum / count, gSum / count, bSum / count);

            for (int dy = 0; dy < bh; ++dy) {
                for (int dx = 0; dx < bw; ++dx) {
                    QRgb orig = img.pixel(x + dx, y + dy);
                    int rr = (avg.red()   * 7 + qRed(orig))   / 8;
                    int gg = (avg.green() * 7 + qGreen(orig)) / 8;
                    int bb = (avg.blue()  * 7 + qBlue(orig))  / 8;
                    img.setPixel(x + dx, y + dy, qRgb(rr, gg, bb));
                }
            }
        }
    }

    m_pixmap = QPixmap::fromImage(img);
    m_pixmap.setDevicePixelRatio(img.devicePixelRatio());
}

// ─── OCR 结果展示 ───

void PinWindow::showOCRResult(const OCRResultData& result)
{
    m_ocrFullText = result.fullText();
    m_ocrTextLabel->setText(m_ocrFullText.isEmpty() ? "(未识别到文字)" : m_ocrFullText);
    m_ocrTimeLabel->setText(QString("识别耗时: %1 ms | %2 个文字块")
                            .arg(result.elapsedMs, 0, 'f', 1)
                            .arg(result.blocks.size()));
    m_ocrPanel->setVisible(true);

    QSize ps = pixmapLogicalSize();
    resize(ps.width(), ps.height() + bottomExtrasHeight());
    layoutToolbar();
    update();
}

void PinWindow::showOCRError(const QString& error)
{
    m_ocrFullText.clear();
    m_ocrTextLabel->setText("OCR 失败: " + error);
    m_ocrTimeLabel->clear();
    m_ocrPanel->setVisible(true);

    QSize ps = pixmapLogicalSize();
    resize(ps.width(), ps.height() + bottomExtrasHeight());
    layoutToolbar();
    update();
}

void PinWindow::hideOCRResult()
{
    m_ocrPanel->setVisible(false);

    QSize ps = pixmapLogicalSize();
    resize(ps.width(), ps.height() + bottomExtrasHeight());
    layoutToolbar();
    update();
}

void PinWindow::showTranslateResult(const QString& translated)
{
    if (translated.isEmpty()) {
        m_translateLabel->setText("(翻译结果为空)");
    } else {
        m_translateLabel->setText("翻译: " + translated);
    }
    m_translateLabel->setVisible(true);
    m_translateLabel->setStyleSheet(
        "color: #a78bfa; font-size: 13px; padding: 6px 0 2px 0;"
        "border-top: 1px solid rgba(99,102,241,80);");

    QSize ps = pixmapLogicalSize();
    resize(ps.width(), ps.height() + bottomExtrasHeight());
    layoutToolbar();
    update();
}

// ─── 合成渲染（图片 + 标注）───

QPixmap PinWindow::renderedPixmap() const
{
    pinLog("renderedPixmap START");
    if (m_pixmap.isNull()) { pinLog("renderedPixmap: null pixmap!"); return {}; }

    // 复制原始 pixmap（已包含马赛克效果）
    // 注意：QPainter 在高 DPR 的 QPixmap 上自动使用逻辑坐标，
    // 而标注在存储时已经是单位逻辑坐标（与 pixmap 逻辑空间一致），无需转换。
    QPixmap result = m_pixmap;

    QPainter painter(&result);
    painter.setRenderHint(QPainter::Antialiasing);

    bool hasAnnotations = !m_strokes.isEmpty();
    if (hasAnnotations) {
        for (const auto& s : m_strokes) {
            QPen pen(s.color, s.width);
            painter.setPen(pen);

            switch (s.type) {
            case Arrow: {
                painter.drawLine(QLineF(s.p1, s.p2));
                double angle = std::atan2(s.p2.y() - s.p1.y(), s.p2.x() - s.p1.x());
                double headLen = 12.0;
                QPointF h1(s.p2.x() - headLen * std::cos(angle - 0.5),
                           s.p2.y() - headLen * std::sin(angle - 0.5));
                QPointF h2(s.p2.x() - headLen * std::cos(angle + 0.5),
                           s.p2.y() - headLen * std::sin(angle + 0.5));
                painter.setBrush(s.color);
                painter.drawPolygon(QPolygonF{s.p2, h1, h2});
                painter.setBrush(Qt::NoBrush);
                break;
            }
            case Brush: {
                if (s.points.size() < 2) break;
                QPainterPath path;
                path.moveTo(s.points[0]);
                for (int i = 1; i < s.points.size(); ++i)
                    path.lineTo(s.points[i]);
                painter.drawPath(path);
                break;
            }
            case Text: {
                QFont font;
                font.setPointSize(s.fontSize);
                painter.setFont(font);
                painter.setPen(s.color);
                painter.drawText(s.textPos, s.text);
                break;
            }
            case Mosaic:
            case None:
                break;
            }
        }
    }

    painter.end();
    pinLog("renderedPixmap END (OK)");
    return result;
}

void PinWindow::doSave()
{
    pinLog("doSave START");
    m_saving = true;
    QPixmap combined = renderedPixmap();
    if (combined.isNull()) {
        pinLog("doSave: pixmap is null, abort");
        m_saving = false;
        return;
    }
    QString defaultDir = QStandardPaths::writableLocation(QStandardPaths::PicturesLocation);
    QString defaultName = "screenshot_" + QDateTime::currentDateTime().toString("yyyyMMdd_HHmmss") + ".png";
    QString path = QFileDialog::getSaveFileName(nullptr, "保存图片",
                                                defaultDir + "/" + defaultName,
                                                "PNG (*.png);;JPG (*.jpg);;BMP (*.bmp)");
    if (!path.isEmpty()) {
        pinLog("doSave: saving to " + path);
        combined.save(path);
        pinLog("doSave: file saved OK");
    } else {
        pinLog("doSave: user cancelled");
    }
    m_saving = false;
    // 保存对话框关闭后 Windows 可能误发 WM_CLOSE，设短暂保护窗口
    startPostModalGuard();
    pinLog("doSave END");
}

void PinWindow::startPostModalGuard()
{
    // 杀死旧定时器（如果有）重新计时，确保保护窗口从最后一次检测到模态开始延伸
    if (m_postModalTimerId != 0) {
        killTimer(m_postModalTimerId);
    }
    m_postModal = true;
    m_postModalTimerId = startTimer(500);  // 500ms 保护
    pinLog("postModal guard ON (500ms timer started)");
}
