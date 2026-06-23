#ifndef CAPTURETOOLBAR_H
#define CAPTURETOOLBAR_H

#include <QWidget>
#include <QPushButton>

class CaptureToolbar : public QWidget {
    Q_OBJECT

public:
    explicit CaptureToolbar(QWidget* parent = nullptr);

    void showNear(const QRect& targetRect);

signals:
    void annotateRequested();
    void pinRequested();
    void ocrRequested();
    void copyRequested();
    void saveRequested();

private:
    QPushButton* m_annotateBtn;
    QPushButton* m_pinBtn;
    QPushButton* m_ocrBtn;
    QPushButton* m_copyBtn;
    QPushButton* m_saveBtn;
    QPushButton* m_closeBtn;
};

#endif
