#ifndef SETTINGSDIALOG_H
#define SETTINGSDIALOG_H

#include <QDialog>
#include <QLineEdit>
#include <QComboBox>
#include <QSpinBox>
#include <QKeySequenceEdit>
#include <QTabWidget>
#include <QCheckBox>

class SettingsDialog : public QDialog {
    Q_OBJECT

public:
    explicit SettingsDialog(QWidget* parent = nullptr);
    ~SettingsDialog() override;

private slots:
    void onAccept();

private:
    void setupUI();
    void loadSettings();
    void saveSettings();

    QTabWidget* m_tabWidget = nullptr;

    // Capture tab
    QComboBox* m_captureMode = nullptr;
    QLineEdit* m_savePath = nullptr;
    QCheckBox* m_autoStart = nullptr;

    // Hotkey tab
    QKeySequenceEdit* m_hotkeyRegion = nullptr;

    // Python tab
    QLineEdit* m_pythonPath = nullptr;
    QSpinBox* m_serverPort = nullptr;

    // Translate tab
    QComboBox* m_translateEngine = nullptr;
    QLineEdit* m_youdaoAppKey = nullptr;
    QLineEdit* m_youdaoAppSecret = nullptr;
    QLineEdit* m_baiduAppId = nullptr;
    QLineEdit* m_baiduSecretKey = nullptr;
};

#endif // SETTINGSDIALOG_H
