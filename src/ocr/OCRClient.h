#ifndef OCRCLIENT_H
#define OCRCLIENT_H

#include <QObject>
#include <QNetworkAccessManager>
#include <QImage>
#include <QRectF>
#include <QVector>
#include <QString>
#include <QJsonObject>

struct OCRTextBlock {
    QString text;
    QRectF boundingBox;
    double confidence = 0.0;
};

struct OCRResultData {
    QVector<OCRTextBlock> blocks;
    double elapsedMs = 0.0;

    QString fullText() const {
        QStringList parts;
        for (const auto& b : blocks) {
            parts.append(b.text);
        }
        return parts.join("");
    }

    QJsonObject toJson() const;
};

class OCRClient : public QObject {
    Q_OBJECT

public:
    explicit OCRClient(QObject* parent = nullptr);

    void setServerUrl(const QString& url);
    void recognize(const QImage& image, const QRect& region = QRect());

signals:
    void recognitionFinished(const OCRResultData& result);
    void recognitionFailed(const QString& error);

private:
    QNetworkAccessManager* m_networkManager;
    QString m_serverUrl = "http://localhost:19528";

    OCRResultData parseResponse(const QByteArray& data);
};

Q_DECLARE_METATYPE(OCRResultData)

#endif // OCRCLIENT_H
