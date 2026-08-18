#ifndef STORAGEWORKER_H
#define STORAGEWORKER_H

#include "devicesample.h"

#include <QObject>
#include <QList>

class DatabaseManager;
class IStorageBackend;
class QTimer;

class StorageWorker : public QObject
{
    Q_OBJECT

public:
    explicit StorageWorker(QObject *parent = nullptr);

public slots:
    void open(const QString &path);
    void save(const DeviceSample &sample);
    void loadRecent(int limit);
    void flush();

signals:
    void opened(bool success, const QString &message);
    void historyReady(const QList<QStringList> &rows);
    void storageFault(const QString &message);

private:
    DatabaseManager *database = nullptr;
    IStorageBackend *backend = nullptr;
    QTimer *flushTimer = nullptr;
    QList<DeviceSample> pendingSamples;
};

#endif
