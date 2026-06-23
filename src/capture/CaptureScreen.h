#ifndef CAPTURESCREEN_H
#define CAPTURESCREEN_H

#include <QWidget>
#include <QPixmap>
#include <QRect>

class QScreen;

class CaptureScreen : public QWidget {
    Q_OBJECT

public:
    explicit CaptureScreen(QWidget* parent = nullptr);

    void startCapture();
    QPixmap getCapturedPixmap() const;
    QRect selectionRect() const { return m_selectionRect; }
    QScreen* screen() const { return m_screen; }

signals:
    void captureFinished(const QPixmap& pixmap);
    void captureCancelled();

protected:
    void paintEvent(QPaintEvent* event) override;
    void mousePressEvent(QMouseEvent* event) override;
    void mouseMoveEvent(QMouseEvent* event) override;
    void mouseReleaseEvent(QMouseEvent* event) override;
    void mouseDoubleClickEvent(QMouseEvent* event) override;
    void keyPressEvent(QKeyEvent* event) override;

private:
    // 交互状态
    enum State { Drawing, Moving, Resizing, Idle };
    enum HandlePos {
        None = -1,
        TopLeft, Top, TopRight,
        Left, Right,
        BottomLeft, Bottom, BottomRight
    };

    static constexpr int kHandleSize = 8;
    static constexpr int kMinSelection = 10;

    HandlePos hitTest(const QPoint& pos) const;
    QRect handleRect(HandlePos h) const;
    void finalizeCapture();

    // 选区约束（不超出屏幕）
    QRect clampSelection(const QRect& r) const;

    QPixmap m_fullScreenPixmap;
    QRect m_selectionRect;
    QScreen* m_screen = nullptr;
    qreal m_dpr = 1.0;

    State m_state = Idle;
    QPoint m_pressPos;      // 鼠标按下时的位置
    QRect m_pressRect;      // 鼠标按下时的选区
    HandlePos m_activeHandle = None;
};

#endif // CAPTURESCREEN_H
