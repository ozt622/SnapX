#include "PythonServiceManager.h"
#include "app/Config.h"
#include <QCoreApplication>
#include <QDir>
#include <QFileInfo>
#include <QNetworkReply>
#include <QNetworkRequest>
#include <QJsonDocument>
#include <QJsonObject>
#include <QProcessEnvironment>
#include <QDebug>

PythonServiceManager::PythonServiceManager(QObject* parent)
    : QObject(parent)
    , m_process(new QProcess(this))
    , m_healthCheckTimer(new QTimer(this))
    , m_retryTimer(new QTimer(this))
    , m_networkManager(new QNetworkAccessManager(this))
{
    m_port = Config::instance()->ocrServerPort();

    connect(m_process, &QProcess::started, this, &PythonServiceManager::onProcessStarted);
    connect(m_process, &QProcess::errorOccurred, this, &PythonServiceManager::onProcessError);
    connect(m_process, QOverload<int, QProcess::ExitStatus>::of(&QProcess::finished),
            this, &PythonServiceManager::onProcessFinished);
    connect(m_healthCheckTimer, &QTimer::timeout, this, &PythonServiceManager::onHealthCheck);
    connect(m_retryTimer, &QTimer::timeout, this, &PythonServiceManager::onRetryService);
    m_retryTimer->setSingleShot(true);
}

PythonServiceManager::~PythonServiceManager()
{
    stopService();
}

void PythonServiceManager::startService()
{
    QString appDir = QCoreApplication::applicationDirPath();

    // Try to find python_service directory:
    //   1. ../python_service   (dev build)
    //   2. ./python_service    (production layout alongside exe)
    QStringList candidates = {
        appDir + "/../python_service",
        appDir + "/python_service",
    };

    QString serviceDir;
    QString mainPy;
    QString pythonExe;

    for (const QString& dir : candidates) {
        QString candidateDir = QDir(dir).absolutePath();
        QString candidatePy = candidateDir + "/main.py";
        if (!QFileInfo::exists(candidatePy))
            continue;

        // Resolve Python exe relative to this candidate
        QString pyPath = Config::instance()->pythonPath();
        QFileInfo pyInfo(pyPath);
        if (pyInfo.isRelative()) {
            pyPath = QDir(candidateDir).absoluteFilePath(pyPath);
        }

        if (QFileInfo::exists(pyPath)) {
            serviceDir = candidateDir;
            mainPy = candidatePy;
            pythonExe = pyPath;
            break;
        }

        // Fallback: bundled embeddable Python (python/python.exe)
        QString embeddedPy = candidateDir + "/python/python.exe";
        if (QFileInfo::exists(embeddedPy)) {
            serviceDir = candidateDir;
            mainPy = candidatePy;
            pythonExe = embeddedPy;
            break;
        }

        qDebug() << "Found main.py at" << candidateDir << "but no Python found";
    }

    if (mainPy.isEmpty()) {
        qWarning() << "Python service not found. Tried:" << candidates;
        emit serviceError("Python 服务文件未找到，请检查安装目录");
        return;
    }

    qDebug() << "Python service dir:" << serviceDir;
    qDebug() << "Python executable:" << pythonExe;

    // Set process environment for reliable Python startup
    QProcessEnvironment env = QProcessEnvironment::systemEnvironment();
    env.insert("PYTHONUNBUFFERED", "1");    // Ensure real-time log output
    env.insert("PYTHONIOENCODING", "utf-8"); // Consistent encoding
    m_process->setProcessEnvironment(env);

    m_process->setWorkingDirectory(serviceDir);
    m_process->start(pythonExe, {mainPy, "--port", QString::number(m_port)});
}

void PythonServiceManager::stopService()
{
    m_healthCheckTimer->stop();
    m_retryTimer->stop();
    m_ready = false;
    m_retryCount = 0;

    if (m_process && m_process->state() != QProcess::NotRunning) {
        // Send graceful shutdown request
        QNetworkRequest request(QUrl(QString("http://localhost:%1/shutdown").arg(m_port)));
        QNetworkReply* reply = m_networkManager->post(request, QByteArray());
        connect(reply, &QNetworkReply::finished, this, [this, reply]() {
            reply->deleteLater();
        });

        if (!m_process->waitForFinished(3000)) {
            m_process->kill();
            m_process->waitForFinished(2000);
        }
    }
}

bool PythonServiceManager::isRunning() const
{
    return m_ready;
}

int PythonServiceManager::port() const
{
    return m_port;
}

void PythonServiceManager::onProcessStarted()
{
    qDebug() << "Python service process started";
    m_healthCheckRetries = 0;
    m_healthCheckTimer->start(500);
}

void PythonServiceManager::onProcessError(QProcess::ProcessError error)
{
    Q_UNUSED(error)
    QString errMsg = m_process->errorString();
    qWarning() << "Python service process error:" << errMsg;
    m_healthCheckTimer->stop();

    if (m_retryCount < MAX_RETRY_ATTEMPTS) {
        qDebug() << "Scheduling retry" << (m_retryCount + 1) << "/" << MAX_RETRY_ATTEMPTS;
        m_retryTimer->start(RETRY_DELAY_MS);
    } else {
        emit serviceError("Python 服务启动失败: " + errMsg);
    }
}

void PythonServiceManager::onProcessFinished(int exitCode, QProcess::ExitStatus exitStatus)
{
    Q_UNUSED(exitStatus)
    m_healthCheckTimer->stop();
    m_ready = false;
    qDebug() << "Python service process finished with code:" << exitCode;

    // Unexpected exit (not from stopService)
    if (exitCode != 0 && m_retryCount < MAX_RETRY_ATTEMPTS) {
        qDebug() << "Unexpected exit, scheduling retry" << (m_retryCount + 1) << "/" << MAX_RETRY_ATTEMPTS;
        m_retryTimer->start(RETRY_DELAY_MS);
        return;
    }

    emit serviceStopped();
}

void PythonServiceManager::onHealthCheck()
{
    QUrl url(QString("http://localhost:%1/health").arg(m_port));
    QNetworkRequest request(url);
    QNetworkReply* reply = m_networkManager->get(request);

    connect(reply, &QNetworkReply::finished, this, [this, reply]() {
        reply->deleteLater();
        if (reply->error() == QNetworkReply::NoError) {
            QByteArray data = reply->readAll();
            QJsonDocument doc = QJsonDocument::fromJson(data);
            QJsonObject root = doc.object();
            bool ocrReady = root["ocr_ready"].toBool(false);
            bool ocrLoading = root["ocr_loading"].toBool(false);

            m_healthCheckTimer->stop();
            m_ready = true;
            m_healthCheckRetries = 0;
            m_retryCount = 0;

            if (ocrReady) {
                qDebug() << "Python service & OCR engine are ready";
            } else if (ocrLoading) {
                qDebug() << "Python service ready, OCR loading in background";
            } else {
                qDebug() << "Python service ready, OCR will load on first request";
            }
            emit serviceReady();
        } else {
            m_healthCheckRetries++;
            if (m_healthCheckRetries >= MAX_RETRIES) {
                m_healthCheckTimer->stop();
                qWarning() << "Python service health check timeout after" << MAX_RETRIES << "retries";

                if (m_retryCount < MAX_RETRY_ATTEMPTS) {
                    qDebug() << "Scheduling retry" << (m_retryCount + 1) << "/" << MAX_RETRY_ATTEMPTS;
                    m_retryTimer->start(RETRY_DELAY_MS);
                } else {
                    emit serviceError("Python 服务启动超时，请检查是否被杀毒软件拦截");
                }
            }
        }
    });
}

void PythonServiceManager::onRetryService()
{
    m_retryCount++;
    qDebug() << "Retrying Python service start (attempt" << m_retryCount << "/" << MAX_RETRY_ATTEMPTS << ")";
    m_healthCheckRetries = 0;

    // Clean up any existing process before retrying
    if (m_process && m_process->state() != QProcess::NotRunning) {
        m_process->kill();
        m_process->waitForFinished(2000);
    }

    startService();
}
