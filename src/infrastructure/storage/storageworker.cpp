#include "storageworker.h"

#include "databasemanager.h"
#include "logger.h"
#include <QTimer>

StorageWorker::StorageWorker(QObject *parent) : QObject(parent) {}

void StorageWorker::open(const QString &path)
{
    database = new DatabaseManager(this);
    backend = database;
    const bool success = database->open(path);
    if (success) {
        flushTimer = new QTimer(this);
        flushTimer->setInterval(500);
        connect(flushTimer, &QTimer::timeout, this, &StorageWorker::flush);
        flushTimer->start();
    }
    emit opened(success, success ? path : database->lastError());
}

void StorageWorker::save(const DeviceSample &sample)
{
    pendingSamples.append(sample);
    if (pendingSamples.size() >= 20)
        flush();
}

void StorageWorker::flush()
{
    if (pendingSamples.isEmpty())
        return;
    auto *sqlite = qobject_cast<DatabaseManager *>(database);
    if (!sqlite || !sqlite->saveBatch(pendingSamples)) {
        const QString message = sqlite ? sqlite->lastError() : "存储线程尚未初始化";
        emit storageFault(message);
        APP_LOG_ERROR("设备数据批量保存失败：" + message);
        return;
    }
    pendingSamples.clear();
}

void StorageWorker::loadRecent(int limit)
{
    if (!database) {
        emit storageFault("存储线程尚未初始化");
        return;
    }
    emit historyReady(backend->recent(limit));
}
