#ifndef OCRRESULTDIALOG_H
#define OCRRESULTDIALOG_H

#include <QDialog>
#include <QTextEdit>
#include <QPushButton>
#include <QLabel>
#include "OCRClient.h"

class TranslateClient;

class OCRResultDialog : public QDialog {
    Q_OBJECT

public:
    explicit OCRResultDialog(QWidget* parent = nullptr);

    void setResult(const OCRResultData& result);
    void setSourceImage(const QImage& image);

private slots:
    void onCopyClicked();
    void onTranslateClicked();

private:
    QTextEdit* m_textEdit;
    QLabel* m_timeLabel;
    QPushButton* m_copyBtn;
    QPushButton* m_translateBtn;
    QPushButton* m_closeBtn;

    OCRResultData m_result;
    TranslateClient* m_translateClient;
};

#endif // OCRRESULTDIALOG_H
