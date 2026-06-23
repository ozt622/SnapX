#ifndef CONFIG_H
#define CONFIG_H

#include <QObject>
#include <QSettings>
#include <QString>
#include <QKeySequence>

class Config : public QObject {
    Q_OBJECT

public:
    static Config* instance();

    // General
    QString language() const;
    bool autoStart() const;
    bool autoCheckUpdate() const;

    // Capture
    QString defaultCaptureMode() const;
    bool copyToClipboard() const;
    bool showMagnifier() const;

    // Hotkeys
    QKeySequence hotkeyCaptureRegion() const;
    QKeySequence hotkeyOCR() const;
    QKeySequence hotkeyPin() const;

    // OCR
    int ocrServerPort() const;
    QString ocrEngine() const;
    QString ocrLanguage() const;

    // Translate
    QString translateEngine() const;
    QString translateFromLang() const;
    QString translateToLang() const;
    QString youdaoAppKey() const;
    QString youdaoAppSecret() const;
    QString baiduAppId() const;
    QString baiduSecretKey() const;

    // Python service
    QString pythonPath() const;
    QString savePath() const;

    // Setters
    void setDefaultCaptureMode(const QString& mode);
    void setAutoStart(bool enabled);
    void setHotkeyCaptureRegion(const QKeySequence& ks);
    void setOcrServerPort(int port);
    void setTranslateEngine(const QString& engine);
    void setYoudaoAppKey(const QString& key);
    void setYoudaoAppSecret(const QString& secret);
    void setSavePath(const QString& path);

private:
    explicit Config(QObject* parent = nullptr);
    QSettings m_settings;
    static Config* s_instance;

    QKeySequence readHotkey(const QString& key, const QString& defaultVal) const;
};

#endif // CONFIG_H
