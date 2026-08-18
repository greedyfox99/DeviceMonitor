#ifndef LOGGER_H
#define LOGGER_H

#include <QFile>
#include <QMutex>
#include <QObject>

class Logger : public QObject
{
    Q_OBJECT

public:
    static Logger &instance();
    void initialize(const QString &filePath);
    void info(const QString &message);
    void warning(const QString &message);
    void error(const QString &message);

signals:
    void messageReady(const QString &message);

private:
    explicit Logger(QObject *parent = nullptr);
    void write(const QString &level, const QString &message);

    QFile file;
    QMutex mutex;
};

#define APP_LOG_INFO(message) Logger::instance().info(message)
#define APP_LOG_WARNING(message) Logger::instance().warning(message)
#define APP_LOG_ERROR(message) Logger::instance().error(message)

#endif
