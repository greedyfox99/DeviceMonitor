#ifndef DATABASEMANAGER_H
#define DATABASEMANAGER_H

#include <QObject>
#include <QSqlDatabase>
#include <QList>
#include <QString>

#include "devicesample.h"
#include "storageapi.h"

// 负责设备监控程序的数据保存，避免主窗口直接处理 SQL。
class DatabaseManager : public QObject, public IStorageBackend
{
    Q_OBJECT

public:
    explicit DatabaseManager(QObject *parent = nullptr);

    bool open(const QString &filePath) override;
    bool saveDeviceSnapshot(const DeviceSample &sample);
    bool saveBatch(const QList<DeviceSample> &samples);
    bool save(const DeviceSample &sample) override { return saveDeviceSnapshot(sample); }
    QList<QStringList> recentSnapshots(int limit = 50);
    QList<QStringList> recent(int limit) override { return recentSnapshots(limit); }
    QString lastError() const override;

private:
    QSqlDatabase database;
    QString errorMessage;
};

#endif
