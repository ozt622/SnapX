#include "CaptureScreen.h"
#include <QScreen>
#include <QGuiApplication>
#include <QCursor>
#include <QPainter>
#include <QMouseEvent>
#include <QKeyEvent>
#include <QToolTip>

CaptureScreen::CaptureScreen(QWidget* parent)
    : QWidget(parent)
{
    setWindowFlags(Qt::FramelessWindowHint | Qt::WindowStaysOnTopHint | Qt::Tool);
    setAttribute(Qt::WA_TranslucentBackground, false);
    setMouseTracking(true);
}

void CaptureScreen::startCapture()
{
    m_selectionRect = QRect();
    m_state = Idle;

    QScreen* screen = QGuiApplication::screenAt(QCursor::pos());
    if (!screen) screen = QGuiApplication::primaryScreen();
    m_screen = screen;
    m_dpr = screen ? screen->devicePixelRatio() : 1.0;

    if (screen) {
        QPixmap fullDesktop = screen->grabWindow(0);
        QRect screenGeo = screen->geometry();
        QRect screenPhysical(
            static_cast<int>(screenGeo.x() * m_dpr),
            static_cast<int>(screenGeo.y() * m_dpr),
            static_cast<int>(screenGeo.width() * m_dpr),
            static_cast<int>(screenGeo.height() * m_dpr)
        );
        m_fullScreenPixmap = fullDesktop.copy(screenPhysical);
        m_fullScreenPixmap.setDevicePixelRatio(m_dpr);
        setGeometry(screenGeo);
    }

    showFullScreen();
    activateWindow();
    raise();
    setCursor(Qt::CrossCursor);
}

QPixmap CaptureScreen::getCapturedPixmap() const
{
    if (m_selectionRect.isValid() && !m_selectionRect.isEmpty()) {
        QRect physical(
            static_cast<int>(m_selectionRect.x() * m_dpr),
            static_cast<int>(m_selectionRect.y() * m_dpr),
            static_cast<int>(m_selectionRect.width() * m_dpr),
            static_cast<int>(m_selectionRect.height() * m_dpr)
        );
        QPixmap result = m_fullScreenPixmap.copy(physical);
        result.setDevicePixelRatio(m_dpr);
        return result;
    }
    return m_fullScreenPixmap;
}

// ─── 手柄命中测试 ───

CaptureScreen::HandlePos CaptureScreen::hitTest(const QPoint& pos) const
{
    if (m_selectionRect.isEmpty()) return None;

    const int hs = kHandleSize;
    QRect r = m_selectionRect;

    // 四角手柄区域
    if (QRect(r.left() - hs, r.top() - hs, hs * 2, hs * 2).contains(pos))
        return TopLeft;
    if (QRect(r.right() - hs, r.top() - hs, hs * 2, hs * 2).contains(pos))
        return TopRight;
    if (QRect(r.left() - hs, r.bottom() - hs, hs * 2, hs * 2).contains(pos))
        return BottomLeft;
    if (QRect(r.right() - hs, r.bottom() - hs, hs * 2, hs * 2).contains(pos))
        return BottomRight;

    // 四边中点手柄区域
    if (QRect(r.left() + r.width() / 2 - hs, r.top() - hs, hs * 2, hs * 2).contains(pos))
        return Top;
    if (QRect(r.left() + r.width() / 2 - hs, r.bottom() - hs, hs * 2, hs * 2).contains(pos))
        return Bottom;
    if (QRect(r.left() - hs, r.top() + r.height() / 2 - hs, hs * 2, hs * 2).contains(pos))
        return Left;
    if (QRect(r.right() - hs, r.top() + r.height() / 2 - hs, hs * 2, hs * 2).contains(pos))
        return Right;

    return None;
}

QRect CaptureScreen::handleRect(HandlePos h) const
{
    QRect r = m_selectionRect;
    int cx = r.left() + r.width() / 2;
    int cy = r.top() + r.height() / 2;
    int hw = kHandleSize;

    switch (h) {
    case TopLeft:     return QRect(r.left() - hw, r.top() - hw, hw * 2, hw * 2);
    case Top:         return QRect(cx - hw, r.top() - hw, hw * 2, hw * 2);
    case TopRight:    return QRect(r.right() - hw, r.top() - hw, hw * 2, hw * 2);
    case Left:        return QRect(r.left() - hw, cy - hw, hw * 2, hw * 2);
    case Right:       return QRect(r.right() - hw, cy - hw, hw * 2, hw * 2);
    case BottomLeft:  return QRect(r.left() - hw, r.bottom() - hw, hw * 2, hw * 2);
    case Bottom:      return QRect(cx - hw, r.bottom() - hw, hw * 2, hw * 2);
    case BottomRight: return QRect(r.right() - hw, r.bottom() - hw, hw * 2, hw * 2);
    default:          return QRect();
    }
}

QRect CaptureScreen::clampSelection(const QRect& r) const
{
    QRect clamped = r;
    QRect bounds = rect(); // widget 大小 = 当前屏幕
    if (clamped.left() < 0) clamped.moveLeft(0);
    if (clamped.top() < 0) clamped.moveTop(0);
    if (clamped.right() > bounds.right()) clamped.setRight(bounds.right());
    if (clamped.bottom() > bounds.bottom()) clamped.setBottom(bounds.bottom());
    if (clamped.width() < kMinSelection) clamped.setWidth(kMinSelection);
    if (clamped.height() < kMinSelection) clamped.setHeight(kMinSelection);
    return clamped;
}

// ─── 鼠标事件 ───

void CaptureScreen::mousePressEvent(QMouseEvent* event)
{
    if (event->button() != Qt::LeftButton) return;

    m_pressPos = event->pos();

    if (m_state == Idle) {
        // 之前没有选区 → 开始绘制新选区
        m_state = Drawing;
        m_selectionRect = QRect(event->pos(), QSize(0, 0));
        return;
    }

    HandlePos h = hitTest(event->pos());
    if (h != None) {
        // 点击在手柄上 → 调整大小
        m_state = Resizing;
        m_pressRect = m_selectionRect;
        m_activeHandle = h;
        return;
    }

    if (m_selectionRect.contains(event->pos())) {
        // 点击在选区内部（非手柄区域）→ 移动选区
        m_state = Moving;
        m_pressRect = m_selectionRect;
        return;
    }

    // 点击在选区外 → 重新绘制
    m_state = Drawing;
    m_selectionRect = QRect(event->pos(), QSize(0, 0));
}

void CaptureScreen::mouseMoveEvent(QMouseEvent* event)
{
    QPoint delta = event->pos() - m_pressPos;

    switch (m_state) {
    case Drawing: {
        QPoint origin = m_pressPos;
        // 首次拖拽时用 pressPos 作为起点
        if (m_selectionRect.isEmpty()) origin = m_pressPos;
        m_selectionRect = QRect(origin, event->pos()).normalized();
        update();
        break;
    }
    case Resizing: {
        QRect r = m_pressRect;
        int h = static_cast<int>(m_activeHandle);
        bool isCorner = (h == TopLeft || h == TopRight || h == BottomLeft || h == BottomRight);

        if (isCorner) {
            // 对角拖拽
            switch (static_cast<HandlePos>(h)) {
            case TopLeft:
                r.setTopLeft(m_pressRect.topLeft() + delta);
                break;
            case TopRight:
                r.setTopRight(m_pressRect.topRight() + delta);
                break;
            case BottomLeft:
                r.setBottomLeft(m_pressRect.bottomLeft() + delta);
                break;
            case BottomRight:
                r.setBottomRight(m_pressRect.bottomRight() + delta);
                break;
            default: break;
            }
        } else {
            // 边中点拖拽
            switch (static_cast<HandlePos>(h)) {
            case Top:
                r.setTop(m_pressRect.top() + delta.y());
                break;
            case Bottom:
                r.setBottom(m_pressRect.bottom() + delta.y());
                break;
            case Left:
                r.setLeft(m_pressRect.left() + delta.x());
                break;
            case Right:
                r.setRight(m_pressRect.right() + delta.x());
                break;
            default: break;
            }
        }
        m_selectionRect = clampSelection(r.normalized());
        update();

        // 显示尺寸提示
        QPoint tipPos(event->globalPosition().x(), event->globalPosition().y() - 30);
        QToolTip::showText(tipPos,
            QString("%1 x %2").arg(m_selectionRect.width()).arg(m_selectionRect.height()));
        break;
    }
    case Moving: {
        QRect r = m_pressRect;
        r.translate(delta);
        m_selectionRect = clampSelection(r);
        update();
        break;
    }
    case Idle:
        // 悬停时更新光标
        HandlePos h = hitTest(event->pos());
        if (m_selectionRect.isValid() && !m_selectionRect.isEmpty()) {
            if (m_selectionRect.contains(event->pos())) {
                setCursor(Qt::SizeAllCursor); // 内部移动
            } else {
                switch (h) {
                case TopLeft: case BottomRight: setCursor(Qt::SizeFDiagCursor); break;
                case TopRight: case BottomLeft: setCursor(Qt::SizeBDiagCursor); break;
                case Top: case Bottom:          setCursor(Qt::SizeVerCursor); break;
                case Left: case Right:          setCursor(Qt::SizeHorCursor); break;
                default:                        setCursor(Qt::CrossCursor); break;
                }
            }
        }
        break;
    }
}

void CaptureScreen::mouseReleaseEvent(QMouseEvent* event)
{
    if (event->button() != Qt::LeftButton) return;

    if (m_state == Drawing) {
        m_selectionRect = m_selectionRect.normalized();
        if (m_selectionRect.width() < kMinSelection || m_selectionRect.height() < kMinSelection) {
            m_selectionRect = QRect();
            m_state = Idle;
            update();
            return;
        }
        // 松手直接确认
        finalizeCapture();
        return;
    }
}

void CaptureScreen::mouseDoubleClickEvent(QMouseEvent* event)
{
    if (event->button() == Qt::LeftButton) {
        if (m_selectionRect.isValid() && !m_selectionRect.isEmpty() &&
            m_selectionRect.contains(event->pos())) {
            finalizeCapture();
        }
    }
}

// ─── 键盘 ───

void CaptureScreen::keyPressEvent(QKeyEvent* event)
{
    if (event->key() == Qt::Key_Escape) {
        m_selectionRect = QRect();
        close();
        emit captureCancelled();
    } else if (event->key() == Qt::Key_Return || event->key() == Qt::Key_Enter) {
        if (m_selectionRect.isValid() && !m_selectionRect.isEmpty()) {
            finalizeCapture();
        }
    } else if (event->key() == Qt::Key_C && event->modifiers() & Qt::ControlModifier) {
        if (m_selectionRect.isValid() && !m_selectionRect.isEmpty()) {
            finalizeCapture();
        }
    }
}

void CaptureScreen::finalizeCapture()
{
    QPixmap result = getCapturedPixmap();
    close();
    emit captureFinished(result);
}

// ─── 绘制 ───

void CaptureScreen::paintEvent(QPaintEvent*)
{
    QPainter painter(this);
    painter.setRenderHint(QPainter::Antialiasing);

    // 完整屏幕截图
    painter.drawPixmap(0, 0, m_fullScreenPixmap);

    // 半透明深色遮罩（带微弱蓝紫色调）
    QColor overlayColor(10, 8, 30, 130);

    if (m_selectionRect.isValid() && !m_selectionRect.isEmpty()) {
        QRect r = m_selectionRect;

        // 四边蒙层
        painter.fillRect(0, 0, width(), r.top(), overlayColor);
        painter.fillRect(0, r.bottom() + 1, width(), height() - r.bottom() - 1, overlayColor);
        painter.fillRect(0, r.top(), r.left(), r.height(), overlayColor);
        painter.fillRect(r.right() + 1, r.top(), width() - r.right() - 1, r.height(), overlayColor);

        // 外发光光晕（渐变紫色-蓝色）
        {
            QRect glowRect = r.adjusted(-4, -4, 4, 4);
            QLinearGradient glowGrad(glowRect.topLeft(), glowRect.bottomRight());
            glowGrad.setColorAt(0.0, QColor(99, 102, 241, 30));
            glowGrad.setColorAt(0.5, QColor(139, 92, 246, 25));
            glowGrad.setColorAt(1.0, QColor(99, 102, 241, 30));
            painter.setPen(Qt::NoPen);
            painter.setBrush(glowGrad);
            painter.drawRoundedRect(QRectF(glowRect), 4, 4);
        }

        // 半透明白色外框
        painter.setBrush(Qt::NoBrush);
        QPen outerPen(QColor(255, 255, 255, 220), 1.5);
        painter.setPen(outerPen);
        painter.drawRect(r);

        // 渐变色内边框（indigo→purple 虚线）
        QLinearGradient borderGrad(r.topLeft(), r.bottomRight());
        borderGrad.setColorAt(0.0, QColor(99, 102, 241));
        borderGrad.setColorAt(0.5, QColor(139, 92, 246));
        borderGrad.setColorAt(1.0, QColor(236, 72, 153));
        QPen innerPen(QBrush(borderGrad), 1.2);
        innerPen.setStyle(Qt::DashLine);
        innerPen.setDashPattern({6, 4});
        painter.setPen(innerPen);
        painter.drawRect(r.adjusted(1, 1, -1, -1));

        // 四角小标记（6px 短线，强调选区角落）
        QPen cornerPen(QColor(99, 102, 241, 180), 2.5);
        painter.setPen(cornerPen);
        const int cs = 10; // corner segment length
        // 左上
        painter.drawLine(r.left(), r.top() - 1, r.left() + cs, r.top() - 1);
        painter.drawLine(r.left() - 1, r.top(), r.left() - 1, r.top() + cs);
        // 右上
        painter.drawLine(r.right() - cs, r.top() - 1, r.right(), r.top() - 1);
        painter.drawLine(r.right() + 1, r.top(), r.right() + 1, r.top() + cs);
        // 左下
        painter.drawLine(r.left(), r.bottom() + 1, r.left() + cs, r.bottom() + 1);
        painter.drawLine(r.left() - 1, r.bottom() - cs, r.left() - 1, r.bottom());
        // 右下
        painter.drawLine(r.right() - cs, r.bottom() + 1, r.right(), r.bottom() + 1);
        painter.drawLine(r.right() + 1, r.bottom() - cs, r.right() + 1, r.bottom());

        // 尺寸标签
        QString sizeText = QString("%1 x %2").arg(r.width()).arg(r.height());
        QFont font("Microsoft YaHei", 10);
        font.setBold(true);
        painter.setFont(font);

        int txtW = 90;
        QRect textRect(r.left() + 4, r.top() - 28, txtW, 24);
        if (textRect.top() < 6) textRect.moveTop(r.bottom() + 4);
        if (textRect.right() > width() - 4) textRect.moveRight(width() - 4);

        // 标签背景（圆角深色卡片）
        painter.setPen(Qt::NoPen);
        painter.setBrush(QColor(20, 20, 45, 210));
        painter.drawRoundedRect(textRect.adjusted(-3, -2, 3, 2), 6, 6);

        // 渐变文字
        QLinearGradient textGrad(textRect.topLeft(), textRect.topRight());
        textGrad.setColorAt(0.0, QColor(167, 139, 250));
        textGrad.setColorAt(1.0, QColor(244, 114, 182));
        painter.setPen(QPen(QBrush(textGrad), 1));
        painter.drawText(textRect, Qt::AlignCenter, sizeText);
    } else {
        // 无选区——显示引导
        painter.fillRect(rect(), QColor(10, 8, 30, 140));
        
        // 引导图标（靶心圆圈）
        painter.setPen(Qt::NoPen);
        int cx = width() / 2, cy = height() / 2 - 30;
        // 外圈
        painter.setBrush(QColor(99, 102, 241, 20));
        painter.drawEllipse(QPoint(cx, cy), 60, 60);
        painter.setBrush(QColor(99, 102, 241, 15));
        painter.drawEllipse(QPoint(cx, cy), 42, 42);
        painter.setBrush(QColor(99, 102, 241, 12));
        painter.drawEllipse(QPoint(cx, cy), 20, 20);
        
        // 十字准星
        painter.setPen(QPen(QColor(139, 92, 246, 120), 1.5));
        painter.drawLine(cx, cy - 18, cx, cy + 18);
        painter.drawLine(cx - 18, cy, cx + 18, cy);

        // 引导文字
        painter.setPen(QColor(200, 200, 230, 200));
        QFont guideFont("Microsoft YaHei", 14);
        guideFont.setBold(true);
        painter.setFont(guideFont);
        painter.drawText(QRect(0, cy + 80, width(), 28), Qt::AlignCenter, 
                         "拖拽鼠标选择截图区域");
        
        painter.setPen(QColor(140, 140, 180, 140));
        QFont hintFont("Microsoft YaHei", 11);
        painter.setFont(hintFont);
        painter.drawText(QRect(0, cy + 108, width(), 22), Qt::AlignCenter, 
                         "Enter 确认  ·  Esc 取消  ·  Ctrl+C 复制");
    }
}
