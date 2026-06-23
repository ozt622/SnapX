#ifndef SCREENGRABBER_H
#define SCREENGRABBER_H

#include <QPixmap>
#include <QRect>

class ScreenGrabber {
public:
    static QPixmap grabFullScreen();
    static QPixmap grabRegion(const QRect& rect);
    static QPixmap grabWindow(uint64_t winId);
};

#endif // SCREENGRABBER_H
