#include "ScreenGrabber.h"
#include <QScreen>
#include <QGuiApplication>

QPixmap ScreenGrabber::grabFullScreen()
{
    QScreen* screen = QGuiApplication::primaryScreen();
    if (screen) {
        return screen->grabWindow(0);
    }
    return QPixmap();
}

QPixmap ScreenGrabber::grabRegion(const QRect& rect)
{
    QPixmap full = grabFullScreen();
    if (!full.isNull() && rect.isValid()) {
        return full.copy(rect);
    }
    return QPixmap();
}

QPixmap ScreenGrabber::grabWindow(uint64_t winId)
{
    QScreen* screen = QGuiApplication::primaryScreen();
    if (screen) {
        return screen->grabWindow(static_cast<WId>(winId));
    }
    return QPixmap();
}
