#include "OCRResultDialog.h"
#include "translate/TranslateClient.h"
#include <QVBoxLayout>
#include <QHBoxLayout>
#include <QClipboard>
#include <QApplication>
#include <QMessageBox>

OCRResultDialog::OCRResultDialog(QWidget* parent)
    : QDialog(parent)
    , m_translateClient(new TranslateClient(this))
{
    setWindowTitle("OCR 识别结果");
    setMinimumSize(500, 400);
    resize(600, 500);

    auto* layout = new QVBoxLayout(this);
    layout->setSpacing(8);

    // Time label
    m_timeLabel = new QLabel(this);
    m_timeLabel->setStyleSheet("color: #8888a8; font-size: 11px; padding: 2px 0;");
    layout->addWidget(m_timeLabel);

    // Text display
    m_textEdit = new QTextEdit(this);
    m_textEdit->setReadOnly(true);
    m_textEdit->setPlaceholderText("识别结果将显示在这里...");
    layout->addWidget(m_textEdit);

    // Buttons
    auto* btnLayout = new QHBoxLayout();

    m_copyBtn = new QPushButton("复制文本", this);
    m_translateBtn = new QPushButton("翻译", this);
    m_closeBtn = new QPushButton("关闭", this);
    m_closeBtn->setObjectName("cancelButton");

    btnLayout->addWidget(m_copyBtn);
    btnLayout->addWidget(m_translateBtn);
    btnLayout->addStretch();
    btnLayout->addWidget(m_closeBtn);

    layout->addLayout(btnLayout);

    // Connections
    connect(m_copyBtn, &QPushButton::clicked, this, &OCRResultDialog::onCopyClicked);
    connect(m_translateBtn, &QPushButton::clicked, this, &OCRResultDialog::onTranslateClicked);
    connect(m_closeBtn, &QPushButton::clicked, this, &QDialog::close);

    connect(m_translateClient, &TranslateClient::translationFinished,
            this, [this](const QString& source, const QString& translated) {
        Q_UNUSED(source)
        m_textEdit->append("\n--- 翻译结果 ---\n" + translated);
        m_translateBtn->setEnabled(true);
    });

    connect(m_translateClient, &TranslateClient::translationFailed,
            this, [this](const QString& error) {
        QMessageBox::warning(this, "翻译失败", error + "\n请尝试重启服务");
        m_translateBtn->setEnabled(true);
    });
}

void OCRResultDialog::setResult(const OCRResultData& result)
{
    m_result = result;
    m_textEdit->clear();

    // Display full text
    m_textEdit->setPlainText(result.fullText());

    // Set time info
    m_timeLabel->setText(QString("识别耗时: %1 ms | 文字块: %2")
                         .arg(result.elapsedMs, 0, 'f', 1)
                         .arg(result.blocks.size()));
}

void OCRResultDialog::setSourceImage(const QImage& image)
{
    Q_UNUSED(image)
    // Could display thumbnail here in future
}

void OCRResultDialog::onCopyClicked()
{
    QClipboard* clipboard = QApplication::clipboard();
    clipboard->setText(m_textEdit->toPlainText());
}

void OCRResultDialog::onTranslateClicked()
{
    QString text = m_result.fullText();
    if (text.isEmpty()) {
        QMessageBox::information(this, "提示", "没有可翻译的文字");
        return;
    }

    m_translateBtn->setEnabled(false);
    m_translateClient->translate(text, "auto", "zh");
}
