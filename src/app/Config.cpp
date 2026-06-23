#include "Config.h"
#include <QCoreApplication>
#include <QDir>

Config* Config::s_instance = nullptr;

Config::Config(QObject* parent)
    : QObject(parent)
    , m_settings("SnapX", "SnapX")
{
}

Config* Config::instance()
{
    if (!s_instance) {
        s_instance = new Config();
    }
    return s_instance;
}

QString Config::language() const
{
    return m_settings.value("General/language", "zh-CN").toString();
}

bool Config::autoStart() const
{
    return m_settings.value("General/auto_start", false).toBool();
}

bool Config::autoCheckUpdate() const
{
    return m_settings.value("General/auto_check_update", false).toBool();
}

QString Config::defaultCaptureMode() const
{
    return m_settings.value("Capture/default_mode", "region").toString();
}

bool Config::copyToClipboard() const
{
    return m_settings.value("Capture/copy_to_clipboard", true).toBool();
}

bool Config::showMagnifier() const
{
    return m_settings.value("Capture/show_magnifier", true).toBool();
}

QKeySequence Config::readHotkey(const QString& key, const QString& defaultVal) const
{
    return QKeySequence(m_settings.value(key, defaultVal).toString());
}

QKeySequence Config::hotkeyCaptureRegion() const
{
    return readHotkey("Hotkey/capture_region", "Ctrl+Shift+X");
}

QKeySequence Config::hotkeyOCR() const
{
    return readHotkey("Hotkey/ocr", "Ctrl+Shift+O");
}

QKeySequence Config::hotkeyPin() const
{
    return readHotkey("Hotkey/pin", "Ctrl+Shift+P");
}

int Config::ocrServerPort() const
{
    return m_settings.value("OCR/server_port", 19528).toInt();
}

QString Config::ocrEngine() const
{
    return m_settings.value("OCR/engine", "paddleocr").toString();
}

QString Config::ocrLanguage() const
{
    return m_settings.value("OCR/language", "ch").toString();
}

QString Config::translateEngine() const
{
    return m_settings.value("Translate/engine", "youdao").toString();
}

QString Config::translateFromLang() const
{
    return m_settings.value("Translate/from_lang", "auto").toString();
}

QString Config::translateToLang() const
{
    return m_settings.value("Translate/to_lang", "zh").toString();
}

QString Config::youdaoAppKey() const
{
    return m_settings.value("Translate/youdao_app_key", "").toString();
}

QString Config::youdaoAppSecret() const
{
    return m_settings.value("Translate/youdao_app_secret", "").toString();
}

QString Config::baiduAppId() const
{
    return m_settings.value("Translate/baidu_app_id", "").toString();
}

QString Config::baiduSecretKey() const
{
    return m_settings.value("Translate/baidu_secret_key", "").toString();
}

QString Config::savePath() const
{
    return m_settings.value("General/save_path", "").toString();
}

void Config::setSavePath(const QString& path)
{
    m_settings.setValue("General/save_path", path);
}

QString Config::pythonPath() const
{
    return m_settings.value("Python/python_path",
                            ".venv/Scripts/python.exe").toString();
}

void Config::setDefaultCaptureMode(const QString& mode)
{
    m_settings.setValue("Capture/default_mode", mode);
}

void Config::setAutoStart(bool enabled)
{
    m_settings.setValue("General/auto_start", enabled);

#ifdef Q_OS_WIN
    // 注册表方式实现开机自启
    QSettings reg("HKEY_CURRENT_USER\\Software\\Microsoft\\Windows\\CurrentVersion\\Run",
                  QSettings::NativeFormat);
    if (enabled) {
        QString appPath = QCoreApplication::applicationFilePath();
        // 使用原生路径格式
        reg.setValue("SnapX", QDir::toNativeSeparators(appPath));
    } else {
        reg.remove("SnapX");
    }
#endif
}

void Config::setHotkeyCaptureRegion(const QKeySequence& ks)
{
    m_settings.setValue("Hotkey/capture_region", ks.toString());
}

void Config::setOcrServerPort(int port)
{
    m_settings.setValue("OCR/server_port", port);
}

void Config::setTranslateEngine(const QString& engine)
{
    m_settings.setValue("Translate/engine", engine);
}

void Config::setYoudaoAppKey(const QString& key)
{
    m_settings.setValue("Translate/youdao_app_key", key);
}

void Config::setYoudaoAppSecret(const QString& secret)
{
    m_settings.setValue("Translate/youdao_app_secret", secret);
}
