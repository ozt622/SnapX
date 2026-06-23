#include "OCRClient.h"
#include <QNetworkReply>
#include <QNetworkRequest>
#include <QJsonDocument>
#include <QJsonArray>
#include <QJsonObject>
#include <QBuffer>
#include <QDebug>

OCRClient::OCRClient(QObject* parent)
    : QObject(parent)
    , m_networkManager(new QNetworkAccessManager(this))
{
}

void OCRClient::setServerUrl(const QString& url)
{
    m_serverUrl = url;
}

void OCRClient::recognize(const QImage& image, const QRect& region)
{
    if (image.isNull()) {
        emit recognitionFailed("图片数据为空");
        return;
    }

    // Convert image to base64
    QByteArray imgData;
    QBuffer buffer(&imgData);
    buffer.open(QIODevice::WriteOnly);
    image.save(&buffer, "PNG");
    buffer.close();

    QString base64 = QString::fromLatin1(imgData.toBase64());

    // Build JSON request
    QJsonObject reqJson;
    reqJson["image_base64"] = base64;

    if (region.isValid() && !region.isEmpty()) {
        QJsonObject regionObj;
        regionObj["x"] = region.x();
        regionObj["y"] = region.y();
        regionObj["w"] = region.width();
        regionObj["h"] = region.height();
        reqJson["region"] = regionObj;
    }

    QJsonDocument doc(reqJson);
    QByteArray postData = doc.toJson(QJsonDocument::Compact);

    // Send POST request
    QUrl url(m_serverUrl + "/ocr/recognize");
    QNetworkRequest request(url);
    request.setHeader(QNetworkRequest::ContentTypeHeader, "application/json");

    QNetworkReply* reply = m_networkManager->post(request, postData);

    connect(reply, &QNetworkReply::finished, this, [this, reply]() {
        reply->deleteLater();

        if (reply->error() != QNetworkReply::NoError) {
            emit recognitionFailed("OCR 服务请求失败: " + reply->errorString());
            return;
        }

        QByteArray responseData = reply->readAll();
        OCRResultData result = parseResponse(responseData);

        if (result.blocks.isEmpty()) {
            emit recognitionFailed("未识别到文字");
            return;
        }

        emit recognitionFinished(result);
    });
}

OCRResultData OCRClient::parseResponse(const QByteArray& data)
{
    OCRResultData result;

    QJsonParseError parseError;
    QJsonDocument doc = QJsonDocument::fromJson(data, &parseError);

    if (parseError.error != QJsonParseError::NoError) {
        qWarning() << "OCR response parse error:" << parseError.errorString();
        return result;
    }

    QJsonObject root = doc.object();
    result.elapsedMs = root["elapsed_ms"].toDouble();

    QJsonArray blocksArray = root["blocks"].toArray();
    for (const auto& blockVal : blocksArray) {
        QJsonObject blockObj = blockVal.toObject();
        OCRTextBlock block;
        block.text = blockObj["text"].toString();
        block.confidence = blockObj["confidence"].toDouble();

        // Parse bounding box (4 points)
        QJsonArray bboxArray = blockObj["bbox"].toArray();
        if (bboxArray.size() >= 4) {
            qreal minX = 1e9, minY = 1e9, maxX = -1e9, maxY = -1e9;
            for (const auto& ptVal : bboxArray) {
                QJsonArray pt = ptVal.toArray();
                if (pt.size() >= 2) {
                    qreal x = pt[0].toDouble();
                    qreal y = pt[1].toDouble();
                    minX = qMin(minX, x);
                    minY = qMin(minY, y);
                    maxX = qMax(maxX, x);
                    maxY = qMax(maxY, y);
                }
            }
            block.boundingBox = QRectF(minX, minY, maxX - minX, maxY - minY);
        }

        result.blocks.append(block);
    }

    return result;
}

QJsonObject OCRResultData::toJson() const
{
    QJsonObject obj;
    obj["elapsed_ms"] = elapsedMs;

    QJsonArray blocksArr;
    for (const auto& b : blocks) {
        QJsonObject blockObj;
        blockObj["text"] = b.text;
        blockObj["confidence"] = b.confidence;

        QJsonArray bboxArr;
        bboxArr.append(QJsonArray{b.boundingBox.left(), b.boundingBox.top()});
        bboxArr.append(QJsonArray{b.boundingBox.right(), b.boundingBox.top()});
        bboxArr.append(QJsonArray{b.boundingBox.right(), b.boundingBox.bottom()});
        bboxArr.append(QJsonArray{b.boundingBox.left(), b.boundingBox.bottom()});
        blockObj["bbox"] = bboxArr;

        blocksArr.append(blockObj);
    }
    obj["blocks"] = blocksArr;

    return obj;
}
