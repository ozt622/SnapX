#include "SettingsDialog.h"
#include "Config.h"
#include "../pin/Logger.h"
#include <QVBoxLayout>
#include <QHBoxLayout>
#include <QFormLayout>
#include <QGroupBox>
#include <QPushButton>
#include <QFileDialog>
#include <QLabel>
#include <QCheckBox>
#include <QMessageBox>

SettingsDialog::SettingsDialog(QWidget* parent)
    : QDialog(parent)
{
    pinLog("=== SettingsDialog CONSTRUCTOR ===");
    setWindowTitle("SnapX 设置");
    setMinimumSize(500, 400);
    setupUI();
    loadSettings();
}

SettingsDialog::~SettingsDialog()
{
    pinLog("=== SettingsDialog DESTRUCTOR ===");
}

void SettingsDialog::setupUI()
{
    auto* mainLayout = new QVBoxLayout(this);

    m_tabWidget = new QTabWidget(this);

    // ── 截图设置 ──
    {
        auto* page = new QWidget();
        auto* layout = new QFormLayout(page);

        m_captureMode = new QComboBox();
        m_captureMode->addItem("区域截图", "region");
        layout->addRow("截图模式:", m_captureMode);

        auto* pathRow = new QHBoxLayout();
        m_savePath = new QLineEdit();
        m_savePath->setPlaceholderText("默认: 系统图片目录");
        auto* browseBtn = new QPushButton("浏览...");
        connect(browseBtn, &QPushButton::clicked, this, [this]() {
            QString dir = QFileDialog::getExistingDirectory(this, "选择保存目录", m_savePath->text());
            if (!dir.isEmpty()) m_savePath->setText(dir);
        });
        pathRow->addWidget(m_savePath);
        pathRow->addWidget(browseBtn);
        layout->addRow("默认保存路径:", pathRow);

        m_autoStart = new QCheckBox("开机自启");
        layout->addRow(m_autoStart);

        m_tabWidget->addTab(page, "截图");
    }

    // ── 快捷键设置 ──
    {
        auto* page = new QWidget();
        auto* layout = new QFormLayout(page);

        m_hotkeyRegion = new QKeySequenceEdit();
        layout->addRow("区域截图:", m_hotkeyRegion);

        m_tabWidget->addTab(page, "快捷键");
    }

    // ── Python 服务设置 ──
    {
        auto* page = new QWidget();
        auto* layout = new QFormLayout(page);

        m_pythonPath = new QLineEdit();
        layout->addRow("Python 解释器路径:", m_pythonPath);

        m_serverPort = new QSpinBox();
        m_serverPort->setRange(1024, 65535);
        layout->addRow("服务端口:", m_serverPort);

        m_tabWidget->addTab(page, "Python 服务");
    }

    // ── 翻译设置 ──
    {
        auto* page = new QWidget();
        auto* layout = new QFormLayout(page);

        m_translateEngine = new QComboBox();
        m_translateEngine->addItem("有道翻译", "youdao");
        m_translateEngine->addItem("百度翻译", "baidu");
        layout->addRow("翻译引擎:", m_translateEngine);

        // 有道配置
        auto* youdaoGroup = new QGroupBox("有道 API");
        auto* youdaoLayout = new QFormLayout(youdaoGroup);
        m_youdaoAppKey = new QLineEdit();
        youdaoLayout->addRow("App Key:", m_youdaoAppKey);
        m_youdaoAppSecret = new QLineEdit();
        m_youdaoAppSecret->setEchoMode(QLineEdit::Password);
        youdaoLayout->addRow("App Secret:", m_youdaoAppSecret);
        layout->addRow(youdaoGroup);

        // 百度配置
        auto* baiduGroup = new QGroupBox("百度 API");
        auto* baiduLayout = new QFormLayout(baiduGroup);
        m_baiduAppId = new QLineEdit();
        baiduLayout->addRow("App ID:", m_baiduAppId);
        m_baiduSecretKey = new QLineEdit();
        m_baiduSecretKey->setEchoMode(QLineEdit::Password);
        baiduLayout->addRow("Secret Key:", m_baiduSecretKey);
        layout->addRow(baiduGroup);

        m_tabWidget->addTab(page, "翻译");
    }

    mainLayout->addWidget(m_tabWidget);

    // 按钮
    auto* btnLayout = new QHBoxLayout();
    btnLayout->addStretch();
    auto* okBtn = new QPushButton("确定");
    auto* cancelBtn = new QPushButton("取消");
    btnLayout->addWidget(okBtn);
    btnLayout->addWidget(cancelBtn);
    mainLayout->addLayout(btnLayout);

    connect(okBtn, &QPushButton::clicked, this, &SettingsDialog::onAccept);
    connect(cancelBtn, &QPushButton::clicked, this, [this]() {
        pinLog("SettingsDialog cancel clicked -> reject()");
        reject();
    });
}

void SettingsDialog::loadSettings()
{
    auto* cfg = Config::instance();

    int modeIdx = m_captureMode->findData(cfg->defaultCaptureMode());
    if (modeIdx >= 0) m_captureMode->setCurrentIndex(modeIdx);

    m_savePath->setText(cfg->savePath());
    m_autoStart->setChecked(cfg->autoStart());

    m_hotkeyRegion->setKeySequence(cfg->hotkeyCaptureRegion());

    m_pythonPath->setText(cfg->pythonPath());
    m_serverPort->setValue(cfg->ocrServerPort());

    int engIdx = m_translateEngine->findData(cfg->translateEngine());
    if (engIdx >= 0) m_translateEngine->setCurrentIndex(engIdx);

    m_youdaoAppKey->setText(cfg->youdaoAppKey());
    m_youdaoAppSecret->setText(cfg->youdaoAppSecret());
    m_baiduAppId->setText(cfg->baiduAppId());
    m_baiduSecretKey->setText(cfg->baiduSecretKey());
}

void SettingsDialog::saveSettings()
{
    auto* cfg = Config::instance();

    cfg->setDefaultCaptureMode(m_captureMode->currentData().toString());
    cfg->setSavePath(m_savePath->text());
    cfg->setAutoStart(m_autoStart->isChecked());

    cfg->setHotkeyCaptureRegion(m_hotkeyRegion->keySequence());

    cfg->setOcrServerPort(m_serverPort->value());
    cfg->setTranslateEngine(m_translateEngine->currentData().toString());
    cfg->setYoudaoAppKey(m_youdaoAppKey->text());
    cfg->setYoudaoAppSecret(m_youdaoAppSecret->text());
}

void SettingsDialog::onAccept()
{
    saveSettings();
    accept();
    QMessageBox::information(this, "SnapX",
        "设置已保存。部分更改（如快捷键、端口）需重启程序后生效。");
}
