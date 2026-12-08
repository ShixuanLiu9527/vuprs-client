#include "core/file_logger.h"

#include <cstdio>
#include <QCoreApplication>
#include <QDateTime>
#include <QDir>
#include <QFile>
#include <QFileInfo>
#include <QMutex>
#include <QMutexLocker>
#include <QStandardPaths>

namespace
{
    constexpr qint64 kMaxLogBytes = 5 * 1024 * 1024;

    QMutex g_mutex;
    QFile g_file;
    QString g_path;
    bool g_installed = false;

    const char *LevelName(QtMsgType type)
    {
        switch (type)
        {
        case QtDebugMsg:
            return "D";
        case QtInfoMsg:
            return "I";
        case QtWarningMsg:
            return "W";
        case QtCriticalMsg:
            return "C";
        case QtFatalMsg:
            return "F";
        }
        return "?";
    }

    void WriteLogLine(const QString &line)
    {
        QMutexLocker locker(&g_mutex);
        if (!g_file.isOpen())
            return;
        const QByteArray bytes = line.toUtf8() + '\n';
        g_file.write(bytes);
        g_file.flush();
    }

    void MessageHandler(QtMsgType type, const QMessageLogContext &context, const QString &message)
    {
        Q_UNUSED(context);
        const QString line = QDateTime::currentDateTime().toString(QStringLiteral("yyyy-MM-dd HH:mm:ss.zzz")) +
                             QStringLiteral(" [") + QString::fromLatin1(LevelName(type)) +
                             QStringLiteral("] ") + message;
        WriteLogLine(line);
        if (type == QtFatalMsg)
            std::abort();
    }
}

QString vuprs::client::logFilePath()
{
    QString directory = QStandardPaths::writableLocation(QStandardPaths::AppLocalDataLocation);
    if (directory.isEmpty())
        directory = QStandardPaths::writableLocation(QStandardPaths::AppDataLocation);
    if (directory.isEmpty())
        directory = QDir(QCoreApplication::applicationDirPath()).filePath(QStringLiteral("logs"));
    else
        directory = QDir(directory).filePath(QStringLiteral("logs"));
    return QDir(directory).filePath(QStringLiteral("client.log"));
}

bool vuprs::client::initializeFileLogging(QString *error)
{
    if (error != nullptr)
        error->clear();

    QMutexLocker locker(&g_mutex);
    if (g_installed)
        return true;

    const QString path = logFilePath();
    const QFileInfo info(path);
    if (!QDir().mkpath(info.absolutePath()))
    {
        if (error != nullptr)
            *error = QStringLiteral("无法创建日志目录: ") + info.absolutePath();
        return false;
    }

    const QString rotated = path + QStringLiteral(".1");
    if (info.exists() && info.size() >= kMaxLogBytes)
    {
        QFile::remove(rotated);
        QFile::rename(path, rotated);
    }

    g_file.setFileName(path);
    if (!g_file.open(QIODevice::WriteOnly | QIODevice::Append | QIODevice::Text))
    {
        if (error != nullptr)
            *error = QStringLiteral("无法打开日志文件 %1: %2").arg(path, g_file.errorString());
        return false;
    }
    g_path = path;
    qInstallMessageHandler(MessageHandler);
    g_installed = true;
    return true;
}

void vuprs::client::shutdownFileLogging()
{
    QMutexLocker locker(&g_mutex);
    if (!g_installed)
        return;
    qInstallMessageHandler(nullptr);
    g_file.close();
    g_installed = false;
}
