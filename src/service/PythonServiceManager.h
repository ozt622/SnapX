#ifndef PYTHONSERVICEMANAGER_H
#define PYTHONSERVICEMANAGER_H

#include <QObject>
#include <QProcess>
#include <QTimer>
#include <QNetworkAccessManager>

class PythonServiceManager : public QObject {
    Q_OBJECT

public:
    explicit PythonServiceManager(QObject* parent = nullptr);
    ~PythonServiceManager();

    void startService();
    void stopService();
    bool isRunning() const;

    int port() const;

signals:
    void serviceReady();
    void serviceStopped();
    void serviceError(const QString& error);

private slots:
    void onProcessStarted();
    void onProcessError(QProcess::ProcessError error);
    void onProcessFinished(int exitCode, QProcess::ExitStatus exitStatus);
    void onHealthCheck();
    void onRetryService();

private:
    QProcess* m_process = nullptr;
    QTimer* m_healthCheckTimer = nullptr;
    QTimer* m_retryTimer = nullptr;
    QNetworkAccessManager* m_networkManager = nullptr;
    bool m_ready = false;
    int m_port = 19528;
    int m_healthCheckRetries = 0;
    int m_retryCount = 0;
    static const int MAX_RETRIES = 90;    // 45s at 500ms intervals (generous for cold boot)
    static const int MAX_RETRY_ATTEMPTS = 3;
    static const int RETRY_DELAY_MS = 5000; // 5s between retries
};

#endif // PYTHONSERVICEMANAGER_H
