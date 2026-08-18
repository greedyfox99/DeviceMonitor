#include "logger.h"

#include <QDateTime>
#include <QDir>
#include <QTextStream>

Logger::Logger(QObject *parent) : QObject(parent) {}

Logger &Logger::instance()
{
    static Logger logger;
    return logger;
}

void Logger::initialize(const QString &filePath)
{
    QMutexLocker locker(&mutex);
    if (file.isOpen())
        file.close();
    QDir().mkpath(QFileInfo(filePath).absolutePath());
    file.setFileName(filePath);
    file.open(QIODevice::WriteOnly | QIODevice::Append | QIODevice::Text);
}

void Logger::info(const QString &message) { write("INFO", message); }
void Logger::warning(const QString &message) { write("WARN", message); }
void Logger::error(const QString &message) { write("ERROR", message); }

void Logger::write(const QString &level, const QString &message)
{
    const QString line = QString("[%1] [%2] %3")
        .arg(QDateTime::currentDateTime().toString(Qt::ISODateWithMs), level, message);
    {
        QMutexLocker locker(&mutex);
        if (file.isOpen()) {
            QTextStream stream(&file);
            stream << line << Qt::endl;
            file.flush();
        }
    }
    emit messageReady(line);
}
