#ifndef IMAGEUTIL_H
#define IMAGEUTIL_H

#include <QString>
#include <QImage>

class ImageUtil {
public:
    ImageUtil() = delete;

    static QString imageToBase64(const QImage& image, const char* format = "PNG");

    static QImage base64ToImage(const QString& base64);
};

#endif
