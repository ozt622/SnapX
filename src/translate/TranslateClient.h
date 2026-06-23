#ifndef TRANSLATECLIENT_H
#define TRANSLATECLIENT_H

#include <QObject>
#include <QNetworkAccessManager>

class TranslateClient : public QObject {
    Q_OBJECT

public:
    explicit TranslateClient(QObject* parent = nullptr);

    void setServerUrl(const QString& url);

    void translate(const QString& text,
                   const QString& fromLang = "auto",
                   const QString& toLang = "zh",
                   const QString& engine = "mymemory");

signals:
    void translationFinished(const QString& source, const QString& translated);
    void translationFailed(const QString& error);

private:
    QNetworkAccessManager* m_networkManager;
    QString m_serverUrl = "http://localhost:19528";
};

#endif // TRANSLATECLIENT_H
