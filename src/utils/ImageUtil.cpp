#include "ImageUtil.h"
#include <QBuffer>
#include <QByteArray>

QString ImageUtil::imageToBase64(const QImage& image, const char* format)
{
    if (image.isNull()) return {};

    QByteArray imgData;
    QBuffer buffer(&imgData);
    buffer.open(QIODevice::WriteOnly);
    image.save(&buffer, format);
    buffer.close();

    return QString::fromLatin1(imgData.toBase64());
}

QImage ImageUtil::base64ToImage(const QString& base64)
{
    QByteArray data = QByteArray::fromBase64(base64.toLatin1());
    QImage image;
    image.loadFromData(data);
    return image;
}
