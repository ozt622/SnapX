#include "SystemTray.h"
#include <QApplication>
#include <QStyle>

SystemTray::SystemTray(QObject* parent)
    : QObject(parent)
{
}

void SystemTray::init()
{
    m_trayIcon = new QSystemTrayIcon(this);
    m_trayIcon->setIcon(QApplication::style()->standardIcon(QStyle::SP_ComputerIcon));
    m_trayIcon->setToolTip("SnapX");

    m_trayMenu = new QMenu();

    // Screenshot action
    m_actionRegion = m_trayMenu->addAction("区域截图");

    m_trayMenu->addSeparator();

    QAction* settingsAction = m_trayMenu->addAction("设置");

    m_trayMenu->addSeparator();

    QAction* restartAction = m_trayMenu->addAction("重启");
    QAction* exitAction = m_trayMenu->addAction("退出");

    m_trayIcon->setContextMenu(m_trayMenu);
    m_trayIcon->show();

    // Connections
    connect(m_actionRegion, &QAction::triggered, this, &SystemTray::captureRegionRequested);
    connect(settingsAction, &QAction::triggered, this, &SystemTray::settingsRequested);
    connect(restartAction,  &QAction::triggered, this, &SystemTray::restartRequested);
    connect(exitAction,     &QAction::triggered, this, &SystemTray::exitRequested);
}

void SystemTray::showNotification(const QString& title, const QString& message)
{
    if (m_trayIcon) {
        m_trayIcon->showMessage(title, message, QSystemTrayIcon::Information, 3000);
    }
}
