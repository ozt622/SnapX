#ifndef SYSTEMTRAY_H
#define SYSTEMTRAY_H

#include <QObject>
#include <QSystemTrayIcon>
#include <QMenu>
#include <QAction>

class SystemTray : public QObject {
    Q_OBJECT

public:
    explicit SystemTray(QObject* parent = nullptr);
    void init();
    void showNotification(const QString& title, const QString& message);

signals:
    void captureRegionRequested();
    void settingsRequested();
    void restartRequested();
    void exitRequested();

private:
    QSystemTrayIcon* m_trayIcon = nullptr;
    QMenu* m_trayMenu = nullptr;
    QAction* m_actionRegion = nullptr;
};

#endif // SYSTEMTRAY_H
