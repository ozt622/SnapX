#ifndef PINWINDOW_H
#define PINWINDOW_H

#include <QWidget>
#include <QPixmap>
#include <QPushButton>
#include <QTextEdit>
#include <QLabel>
#include "ocr/OCRClient.h"

class PinWindow : public QWidget {
    Q_OBJECT
public:
    // 标注工具类型
    enum AnnotTool { None, Arrow, Brush, Mosaic, Text };

    explicit PinWindow(const QPixmap& pixmap, QWidget* parent = nullptr);
    void setPixmap(const QPixmap& pixmap);
    QPixmap pixmap() const { return m_pixmap; }
    void setOpacity(qreal opacity);

    void showOCRResult(const OCRResultData& result);
    void showOCRError(const QString& error);
    void showTranslateResult(const QString& translated);
    void hideOCRResult();
    QPixmap renderedPixmap() const;

signals:
    void ocrRequested(const QPixmap& pixmap);
    void translateRequested();
    void copyRequested();
    void saveRequested();

protected:
    void paintEvent(QPaintEvent* event) override;
    void mousePressEvent(QMouseEvent* event) override;
    void mouseMoveEvent(QMouseEvent* event) override;
    void mouseReleaseEvent(QMouseEvent* event) override;
    void mouseDoubleClickEvent(QMouseEvent* event) override;
    void wheelEvent(QWheelEvent* event) override;
    void contextMenuEvent(QContextMenuEvent* event) override;
    void keyPressEvent(QKeyEvent* event) override;
    void focusOutEvent(QFocusEvent* event) override;
    void closeEvent(QCloseEvent* event) override;
    void timerEvent(QTimerEvent* event) override;
    bool nativeEvent(const QByteArray& eventType, void* message, qintptr* result) override;
    bool event(QEvent* event) override;
    bool eventFilter(QObject* obj, QEvent* event) override;

private:
    void updateHighlight(bool on);
    void createToolbar();
    void layoutToolbar();
    int bottomExtrasHeight() const;
    QSize pixmapLogicalSize() const;
    QPointF widgetToImage(const QPoint& widgetPos) const;
    QPointF imageToPixmap(const QPointF& imagePos) const;
    QRect imageRect() const;

    // 标注
    void setAnnotating(bool on);
    void selectAnnotTool(AnnotTool tool);
    void applyMosaic(const QPointF& p1, const QPointF& p2);
    void commitText();
    void paintAnnotations(QPainter& painter);
    void doSave();           // 统一保存入口，带 m_saving 保护
    void startPostModalGuard(); // 启动通用模态后 WM_CLOSE 保护定时器

    struct AnnotStroke {
        AnnotTool type = None;
        QColor color = Qt::red;
        int width = 3;
        QPointF p1, p2;              // arrow
        QVector<QPointF> points;      // brush
        QString text;                 // text
        QPointF textPos;
        int fontSize = 16;
    };

    QPixmap m_pixmap;
    qreal m_scaleFactor = 1.0;
    QPoint m_dragStartPos;
    bool m_highlighted = false;
    bool m_annotating = false;
    AnnotTool m_annotTool = None;
    QList<AnnotStroke> m_strokes;
    AnnotStroke m_currentStroke;
    bool m_drawingStroke = false;
    bool m_saving = false;                   // 防止保存对话框期间关闭窗口
    bool m_postModal = false;               // 模态对话框关闭后短暂窗口关闭保护（通用）
    int  m_postModalTimerId = 0;            // 模态后保护定时器 ID

    // 底边工具栏
    static constexpr int kToolbarHeight = 32;
    static constexpr int kSubToolbarHeight = 28;
    QWidget* m_toolbar = nullptr;
    QWidget* m_subToolbar = nullptr;       // 标注子工具栏
    QPushButton* m_btnAnnotate = nullptr;
    QPushButton* m_btnArrow = nullptr;
    QPushButton* m_btnBrush = nullptr;
    QPushButton* m_btnMosaic = nullptr;
    QPushButton* m_btnText = nullptr;
    QPushButton* m_btnOCR = nullptr;
    QPushButton* m_btnTranslate = nullptr;
    QPushButton* m_btnCopy = nullptr;
    QPushButton* m_btnSave = nullptr;
    QPushButton* m_btnClose = nullptr;

    // 内联文字输入控件
    QTextEdit* m_textEdit = nullptr;

    // OCR 结果显示面板
    QWidget* m_ocrPanel = nullptr;
    QLabel* m_ocrTextLabel = nullptr;
    QLabel* m_ocrTimeLabel = nullptr;
    QLabel* m_translateLabel = nullptr;
    QPushButton* m_ocrCopyBtn = nullptr;
    QPushButton* m_ocrCloseBtn = nullptr;
    QString m_ocrFullText;
};

#endif
