#include "ScreenUtil.h"
#include <QScreen>
#include <QGuiApplication>

QPixmap ScreenUtil::captureScreen(int screenIndex)
{
    QList<QScreen*> screens = QGuiApplication::screens();

    if (screenIndex >= 0 && screenIndex < screens.size()) {
        return screens[screenIndex]->grabWindow(0);
    }

    // Default: primary screen
    QScreen* screen = QGuiApplication::primaryScreen();
    if (screen) {
        return screen->grabWindow(0);
    }
    return QPixmap();
}

QRect ScreenUtil::screenGeometry(int screenIndex)
{
    QList<QScreen*> screens = QGuiApplication::screens();

    if (screenIndex >= 0 && screenIndex < screens.size()) {
        return screens[screenIndex]->geometry();
    }

    QScreen* screen = QGuiApplication::primaryScreen();
    if (screen) {
        return screen->geometry();
    }
    return QRect(0, 0, 1920, 1080);
}

int ScreenUtil::screenCount()
{
    return QGuiApplication::screens().size();
}
