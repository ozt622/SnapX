#ifndef SCREENUTIL_H
#define SCREENUTIL_H

#include <QPixmap>
#include <QRect>

class ScreenUtil {
public:
    ScreenUtil() = delete;

    static QPixmap captureScreen(int screenIndex = -1);

    static QRect screenGeometry(int screenIndex = -1);

    static int screenCount();
};

#endif
