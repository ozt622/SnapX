#include "Logger.h"
#include <QFile>
#include <QTextStream>
#include <QDateTime>
#include <QStandardPaths>
#include <windows.h>

static QString s_logPath()
{
    static QString path;
    if (path.isEmpty()) {
        QString dir = QStandardPaths::writableLocation(QStandardPaths::TempLocation);
        path = dir + "/snapx_pin_debug.log";
    }
    return path;
}

void pinLog(const QString& msg)
{
    QString line = QDateTime::currentDateTime().toString("hh:mm:ss.zzz ") + msg + "\n";

    // 文件日志
    QFile f(s_logPath());
    if (f.open(QIODevice::Append | QIODevice::Text)) {
        f.write(line.toUtf8());
        f.flush();
        f.close();
    }

    // 同时输出到调试器 (DebugView 可查看)
    OutputDebugStringA(line.toUtf8().constData());
}
