#include "TranslateClient.h"
#include <QNetworkReply>
#include <QNetworkRequest>
#include <QJsonDocument>
#include <QJsonObject>
#include <QDebug>

TranslateClient::TranslateClient(QObject* parent)
    : QObject(parent)
    , m_networkManager(new QNetworkAccessManager(this))
{
}

void TranslateClient::setServerUrl(const QString& url)
{
    m_serverUrl = url;
}

void TranslateClient::translate(const QString& text,
                                 const QString& fromLang,
                                 const QString& toLang,
                                 const QString& engine)
{
    if (text.trimmed().isEmpty()) {
        emit translationFailed("翻译文本为空");
        return;
    }

    QJsonObject reqJson;
    reqJson["text"] = text;
    reqJson["from_lang"] = fromLang;
    reqJson["to_lang"] = toLang;
    reqJson["engine"] = engine;

    QJsonDocument doc(reqJson);
    QByteArray postData = doc.toJson(QJsonDocument::Compact);

    QUrl url(m_serverUrl + "/translate");
    QNetworkRequest request(url);
    request.setHeader(QNetworkRequest::ContentTypeHeader, "application/json");

    QNetworkReply* reply = m_networkManager->post(request, postData);

    connect(reply, &QNetworkReply::finished, this, [this, reply]() {
        reply->deleteLater();

        if (reply->error() != QNetworkReply::NoError) {
            emit translationFailed("翻译服务请求失败: " + reply->errorString());
            return;
        }

        QByteArray responseData = reply->readAll();
        QJsonDocument doc = QJsonDocument::fromJson(responseData);
        QJsonObject root = doc.object();

        if (root.contains("detail")) {
            emit translationFailed("翻译错误: " + root["detail"].toString());
            return;
        }

        QString source = root["source_text"].toString();
        QString translated = root["translated_text"].toString();

        emit translationFinished(source, translated);
    });
}
