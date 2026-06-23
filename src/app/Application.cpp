#include "Application.h"
#include "Config.h"
#include "SettingsDialog.h"
#include <QScreen>
#include "hotkey/GlobalHotkeyManager.h"
#include "tray/SystemTray.h"
#include "service/PythonServiceManager.h"
#include "capture/CaptureScreen.h"
#include "capture/CaptureToolbar.h"
#include "pin/PinManager.h"
#include "pin/PinWindow.h"
#include "annotation/AnnotationCanvas.h"
#include "ocr/OCRClient.h"
#include "ocr/OCRResultDialog.h"
#include "translate/TranslateClient.h"

#include <QClipboard>
#include <QFile>
#include <QFileDialog>
#include <QMessageBox>
#include <QStandardPaths>
#include <QDateTime>
#include <QProcess>
#include <QDebug>

Application::Application(int& argc, char** argv)
    : QApplication(argc, argv)
{
    setApplicationName("SnapX");
    setApplicationVersion("1.0.0");
    setOrganizationName("SnapX");
    setQuitOnLastWindowClosed(false);  // 托盘程序：只有显式退出才关闭

    // Register metatypes
    qRegisterMetaType<OCRResultData>("OCRResultData");
}

Application::~Application()
{
    if (m_pythonService) {
        m_pythonService->stopService();
    }
}

void Application::init()
{
    // Load QSS
    QFile qssFile(":/styles/main.qss");
    if (qssFile.open(QFile::ReadOnly)) {
        setStyleSheet(qssFile.readAll());
        qssFile.close();
    }

    // Config
    Config::instance();

    // Capture screen
    m_captureScreen = new CaptureScreen(nullptr);
    connect(m_captureScreen, &CaptureScreen::captureFinished,
            this, [this](const QPixmap& pixmap) {
        // 保存选区矩形，用于工具栏定位
        m_lastSelectionRect = m_captureScreen->selectionRect();
        // 将选区坐标映射到全局坐标
        if (m_captureScreen->screen() && m_lastSelectionRect.isValid()) {
            m_lastSelectionRect.translate(m_captureScreen->screen()->geometry().topLeft());
        }
        onCaptureFinished(pixmap);
    });

    // Pin manager
    m_pinManager = new PinManager(this);

    // OCR client
    m_ocrClient = new OCRClient(this);
    m_ocrClient->setServerUrl(
        QString("http://localhost:%1").arg(Config::instance()->ocrServerPort())
    );

    // System tray
    m_tray = new SystemTray(this);
    m_tray->init();
    connect(m_tray, &SystemTray::captureRegionRequested, this, [this]() {
        startCapture();
    });
    connect(m_tray, &SystemTray::settingsRequested, this, [this]() {
        SettingsDialog dlg;
        dlg.exec();
    });
    connect(m_tray, &SystemTray::restartRequested, this, &Application::onRestart);
    connect(m_tray, &SystemTray::exitRequested, this, &Application::onExit);

    // Global hotkeys
    registerGlobalHotkeys();

    // Python service
    m_pythonService = new PythonServiceManager(this);
    connect(m_pythonService, &PythonServiceManager::serviceError, this, [this](const QString& err) {
        qWarning() << "Service error:" << err;
        m_tray->showNotification("OCR/翻译服务", err);
    });
    connect(m_pythonService, &PythonServiceManager::serviceReady, this, [this]() {
        qDebug() << "Python service ready";
    });
    m_pythonService->startService();
}

void Application::registerGlobalHotkeys()
{
    m_hotkeyManager = GlobalHotkeyManager::instance();
    connect(m_hotkeyManager, &GlobalHotkeyManager::hotkeyActivated,
            this, &Application::onHotkeyActivated);

    auto* cfg = Config::instance();
    m_hotkeyManager->registerHotkey("capture_region", cfg->hotkeyCaptureRegion());
    m_hotkeyManager->registerHotkey("pin",            cfg->hotkeyPin());
}

void Application::onHotkeyActivated(const QString& id)
{
    if (id == "capture_region") {
        startCapture();
    } else if (id == "pin") {
        onShowAllPins();
    }
}

void Application::startCapture()
{
    // Close any existing toolbar/canvas
    if (m_currentToolbar) {
        m_currentToolbar->close();
        m_currentToolbar->deleteLater();
        m_currentToolbar = nullptr;
    }
    if (m_currentCanvas) {
        m_currentCanvas->close();
        m_currentCanvas->deleteLater();
        m_currentCanvas = nullptr;
    }

    m_captureScreen->startCapture();
}

void Application::onCaptureFinished(const QPixmap& pixmap)
{
    if (pixmap.isNull()) return;

    m_lastCapture = pixmap;

    // Copy to clipboard
    if (Config::instance()->copyToClipboard()) {
        QClipboard* clipboard = QApplication::clipboard();
        clipboard->setPixmap(pixmap);
    }

    // Show pinned image directly
    onPin();
}

void Application::showCaptureToolbar(const QPixmap& pixmap)
{
    if (m_currentToolbar) {
        m_currentToolbar->close();
        m_currentToolbar->deleteLater();
    }

    m_currentToolbar = new CaptureToolbar();
    m_currentToolbar->setAttribute(Qt::WA_DeleteOnClose);

    connect(m_currentToolbar, &CaptureToolbar::annotateRequested, this, &Application::onAnnotate);
    connect(m_currentToolbar, &CaptureToolbar::pinRequested, this, &Application::onPin);
    connect(m_currentToolbar, &CaptureToolbar::ocrRequested, this, [this]() {
        onOCR(m_lastCapture);
    });
    connect(m_currentToolbar, &CaptureToolbar::copyRequested, this, &Application::onCopy);
    connect(m_currentToolbar, &CaptureToolbar::saveRequested, this, &Application::onSave);

    // 在选区附近显示工具栏
    m_currentToolbar->showNear(m_lastSelectionRect);
}

void Application::onAnnotate()
{
    if (m_lastCapture.isNull()) return;

    if (m_currentToolbar) {
        m_currentToolbar->close();
        m_currentToolbar = nullptr;
    }

    auto* canvas = new AnnotationCanvas();
    canvas->setAttribute(Qt::WA_DeleteOnClose);
    canvas->setImage(m_lastCapture);
    canvas->resize(m_lastCapture.size());
    canvas->show();

    m_currentCanvas = canvas;
}

void Application::onPin()
{
    if (m_lastCapture.isNull()) return;

    auto* pin = m_pinManager->createPin(m_lastCapture);
    if (pin && m_lastSelectionRect.isValid()) {
        pin->move(m_lastSelectionRect.topLeft());
    }
    if (pin) {
        pin->activateWindow();
        pin->raise();

        connect(pin, &PinWindow::ocrRequested,       this, [this, pin]() {
            onOCRForPin(pin);
        });
        connect(pin, &PinWindow::translateRequested, this, [this, pin]() {
            onTranslatePin(pin);
        });
        connect(pin, &PinWindow::copyRequested,      this, [this, pin]() {
            QPixmap rendered = pin->renderedPixmap();
            if (!rendered.isNull()) {
                QApplication::clipboard()->setPixmap(rendered);
                m_tray->showNotification("SnapX", "已复制到剪贴板（含标注）");
            }
        });
        connect(pin, &PinWindow::saveRequested,      this, [this, pin]() {
            onSavePin(pin->renderedPixmap());
        });
    }

    if (m_currentToolbar) {
        m_currentToolbar->close();
        m_currentToolbar = nullptr;
    }
}

void Application::onOCR(const QPixmap& pixmap)
{
    if (pixmap.isNull()) return;

    if (!m_pythonService->isRunning()) {
        QMessageBox::warning(nullptr, "OCR 不可用", "Python OCR 服务未启动，请尝试重启服务后重试");
        return;
    }

    // 断开旧连接避免冲突
    QObject::disconnect(m_ocrClient, &OCRClient::recognitionFinished, nullptr, nullptr);
    QObject::disconnect(m_ocrClient, &OCRClient::recognitionFailed, nullptr, nullptr);

    auto* dialog = new OCRResultDialog();
    dialog->setAttribute(Qt::WA_DeleteOnClose);

    connect(m_ocrClient, &OCRClient::recognitionFinished,
            dialog, &OCRResultDialog::setResult);

    connect(m_ocrClient, &OCRClient::recognitionFailed,
            dialog, [dialog](const QString& error) {
        QMessageBox::warning(dialog, "OCR 失败", error + "\n请尝试重启服务");
        dialog->close();
    });

    dialog->show();
    m_ocrClient->recognize(pixmap.toImage());
}

void Application::onOCRForPin(PinWindow* pin)
{
    if (!pin || pin->pixmap().isNull()) return;

    if (!m_pythonService->isRunning()) {
        QMessageBox::warning(nullptr, "OCR 不可用", "Python OCR 服务未启动，请尝试重启服务后重试");
        return;
    }

    // 断开旧 pin 的所有 OCR 信号连接
    if (m_ocrPin) {
        QObject::disconnect(m_ocrClient, nullptr, m_ocrPin.data(), nullptr);
    }
    QObject::disconnect(m_ocrClient, nullptr, pin, nullptr);
    m_ocrPin = pin;

    // 连接到当前 pin
    connect(m_ocrClient, &OCRClient::recognitionFinished,
            pin, &PinWindow::showOCRResult);
    connect(m_ocrClient, &OCRClient::recognitionFailed,
            pin, &PinWindow::showOCRError);

    m_ocrClient->recognize(pin->pixmap().toImage());
}

void Application::onCopy()
{
    if (m_lastCapture.isNull()) return;

    QClipboard* clipboard = QApplication::clipboard();
    clipboard->setPixmap(m_lastCapture);
    m_tray->showNotification("SnapX", "已复制到剪贴板");

    if (m_currentToolbar) {
        m_currentToolbar->close();
        m_currentToolbar = nullptr;
    }
}

void Application::onSave()
{
    if (m_lastCapture.isNull()) return;

    QString defaultDir = Config::instance()->savePath();
    if (defaultDir.isEmpty()) {
        defaultDir = QStandardPaths::writableLocation(QStandardPaths::PicturesLocation);
    }
    QString defaultPath = defaultDir + "/screenshot_" +
        QDateTime::currentDateTime().toString("yyyyMMdd_HHmmss") + ".png";

    QString path = QFileDialog::getSaveFileName(
        nullptr, "保存截图", defaultPath,
        "PNG (*.png);;JPG (*.jpg);;BMP (*.bmp)");

    if (!path.isEmpty()) {
        m_lastCapture.save(path);
        m_tray->showNotification("SnapX", "截图已保存");
    }

    if (m_currentToolbar) {
        m_currentToolbar->close();
        m_currentToolbar = nullptr;
    }
}

void Application::onSavePin(const QPixmap& pixmap)
{
    if (pixmap.isNull()) return;

    QString defaultDir = Config::instance()->savePath();
    if (defaultDir.isEmpty()) {
        defaultDir = QStandardPaths::writableLocation(QStandardPaths::PicturesLocation);
    }
    QString defaultPath = defaultDir + "/screenshot_" +
        QDateTime::currentDateTime().toString("yyyyMMdd_HHmmss") + ".png";

    QString path = QFileDialog::getSaveFileName(
        nullptr, "保存截图", defaultPath,
        "PNG (*.png);;JPG (*.jpg);;BMP (*.bmp)");

    if (!path.isEmpty()) {
        pixmap.save(path);
        m_tray->showNotification("SnapX", "截图已保存");
    }
}

void Application::onTranslatePin(PinWindow* pin)
{
    if (!pin || pin->pixmap().isNull()) return;

    if (!m_pythonService->isRunning()) {
        QMessageBox::warning(nullptr, "翻译不可用", "Python OCR 服务未启动，请尝试重启服务后重试");
        return;
    }

    // 断开旧 pin 的所有 OCR 信号连接
    if (m_ocrPin) {
        QObject::disconnect(m_ocrClient, nullptr, m_ocrPin.data(), nullptr);
    }
    // 也断开新 pin 上的旧连接（防重复点击）
    QObject::disconnect(m_ocrClient, nullptr, pin, nullptr);
    m_ocrPin = pin;

    // 第一步：OCR 提取文字
    connect(m_ocrClient, &OCRClient::recognitionFinished,
            pin, &PinWindow::showOCRResult);

    // OCR 完成后 → 自动翻译（用 pin 作 context，pin 销毁时自动断开）
    connect(m_ocrClient, &OCRClient::recognitionFinished,
            pin, [this, pin](const OCRResultData& result) {
        QString text = result.fullText();
        if (text.isEmpty()) {
            pin->showTranslateResult("(无可翻译文字)");
            return;
        }
        auto* translateClient = new TranslateClient(pin);
        translateClient->setServerUrl("http://localhost:" + QString::number(m_pythonService->port()));

        connect(translateClient, &TranslateClient::translationFinished,
                pin, [pin](const QString&, const QString& translated) {
            pin->showTranslateResult(translated);
        });
        connect(translateClient, &TranslateClient::translationFailed,
                pin, [pin](const QString& error) {
            pin->showTranslateResult("翻译失败: " + error);
        });

        translateClient->translate(text, "auto", "zh", "mymemory");
    });

    connect(m_ocrClient, &OCRClient::recognitionFailed,
            pin, &PinWindow::showOCRError);

    m_ocrClient->recognize(pin->pixmap().toImage());
}

void Application::onShowAllPins()
{
    auto pins = m_pinManager->activePins();
    for (auto* pin : pins) {
        pin->show();
        pin->raise();
    }
}

void Application::onRestart()
{
    // 1. 安全停止 Python OCR/翻译服务（通过 QProcess 跟踪，而非端口杀进程）
    if (m_pythonService) {
        m_pythonService->stopService();
    }

    // 2. 启动新实例
    QString appPath = QCoreApplication::applicationFilePath();
    QProcess::startDetached(appPath, QStringList());

    // 3. 退出当前实例
    quit();
}

void Application::onExit()
{
    if (m_pythonService) {
        m_pythonService->stopService();
    }
    quit();
}
