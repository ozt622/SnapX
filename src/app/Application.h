#ifndef APPLICATION_H
#define APPLICATION_H

#include <QApplication>
#include <QPixmap>
#include <QPointer>
#include "capture/CaptureScreen.h"
#include "pin/PinManager.h"

class SystemTray;
class GlobalHotkeyManager;
class PythonServiceManager;
class OCRClient;
class AnnotationCanvas;
class CaptureToolbar;
class PinWindow;

class Application : public QApplication {
    Q_OBJECT

public:
    Application(int& argc, char** argv);
    ~Application();

    void init();

private slots:
    void onHotkeyActivated(const QString& id);
    void startCapture();
    void onCaptureFinished(const QPixmap& pixmap);
    void onShowAllPins();
    void onRestart();
    void onExit();

    // Capture toolbar actions
    void onAnnotate();
    void onPin();
    void onOCR(const QPixmap& pixmap);
    void onOCRForPin(PinWindow* pin);
    void onCopy();
    void onSave();
    void onSavePin(const QPixmap& pixmap);
    void onTranslatePin(PinWindow* pin);

private:
    void registerGlobalHotkeys();
    void showCaptureToolbar(const QPixmap& pixmap);

    SystemTray* m_tray = nullptr;
    GlobalHotkeyManager* m_hotkeyManager = nullptr;
    PythonServiceManager* m_pythonService = nullptr;
    CaptureScreen* m_captureScreen = nullptr;
    PinManager* m_pinManager = nullptr;
    OCRClient* m_ocrClient = nullptr;

    // Last capture state
    QPixmap m_lastCapture;
    QRect m_lastSelectionRect;
    CaptureToolbar* m_currentToolbar = nullptr;
    AnnotationCanvas* m_currentCanvas = nullptr;

    // Current OCR pin
    QPointer<PinWindow> m_ocrPin;
};

#endif // APPLICATION_H
