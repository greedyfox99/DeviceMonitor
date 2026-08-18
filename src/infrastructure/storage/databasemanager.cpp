#include "databasemanager.h"

#include <QDateTime>
#include <QSqlDatabase>
#include <QSqlError>
#include <QSqlQuery>

DatabaseManager::DatabaseManager(QObject *parent)
    : QObject(parent)
{
}

bool DatabaseManager::open(const QString &filePath)
{
    const QString connectionName = "device-monitor-sqlite";

    if (QSqlDatabase::contains(connectionName)) {
        database = QSqlDatabase::database(connectionName);
    } else {
        database = QSqlDatabase::addDatabase("QSQLITE", connectionName);
    }

    database.setDatabaseName(filePath);

    if (!database.open()) {
        errorMessage = database.lastError().text();
        return false;
    }

    // user_version is SQLite's small, transaction-friendly schema version.
    // Future releases should add numbered migrations here instead of asking
    // users to delete the production database.
    QSqlQuery versionQuery(database);
    if (!versionQuery.exec("PRAGMA user_version")) {
        errorMessage = versionQuery.lastError().text();
        return false;
    }
    int schemaVersion = 0;
    if (versionQuery.next())
        schemaVersion = versionQuery.value(0).toInt();

    // 第一次运行时创建保存设备采样数据的表。
    QSqlQuery query(database);
    const bool created = query.exec(
        "CREATE TABLE IF NOT EXISTS oil_samples ("
        "id INTEGER PRIMARY KEY AUTOINCREMENT,"
        "device_name TEXT NOT NULL,"
        "scene TEXT NOT NULL,"
        "motor_current REAL NOT NULL,"
        "line_voltage REAL NOT NULL,"
        "wellhead_pressure REAL NOT NULL,"
        "temperature REAL NOT NULL,"
        "stroke_count INTEGER NOT NULL,"
        "flow_rate REAL NOT NULL,"
        "liquid_level REAL NOT NULL,"
        "status TEXT NOT NULL,"
        "created_at TEXT NOT NULL)"
    );

    if (!created)
        errorMessage = query.lastError().text();

    if (created && schemaVersion < 1) {
        QSqlQuery migration(database);
        if (!migration.exec("PRAGMA user_version = 1")) {
            errorMessage = migration.lastError().text();
            return false;
        }
    }

    return created;
}

bool DatabaseManager::saveDeviceSnapshot(const DeviceSample &sample)
{
    return saveBatch({sample});
}

bool DatabaseManager::saveBatch(const QList<DeviceSample> &samples)
{
    if (samples.isEmpty())
        return true;
    if (!database.isValid() || !database.isOpen()) {
        errorMessage = "数据库还没有打开";
        return false;
    }

    if (!database.transaction()) {
        errorMessage = database.lastError().text();
        return false;
    }
    QSqlQuery query(database);
    query.prepare(
        "INSERT INTO oil_samples "
        "(device_name, scene, motor_current, line_voltage, wellhead_pressure, "
        "temperature, stroke_count, flow_rate, liquid_level, status, created_at) "
        "VALUES (?, ?, ?, ?, ?, ?, ?, ?, ?, ?, ?)"
    );
    for (const DeviceSample &sample : samples) {
        query.bindValue(0, sample.deviceName);
        query.bindValue(1, sample.scene);
        query.bindValue(2, sample.motorCurrent);
        query.bindValue(3, sample.lineVoltage);
        query.bindValue(4, sample.wellheadPressure);
        query.bindValue(5, sample.temperature);
        query.bindValue(6, sample.strokeCount);
        query.bindValue(7, sample.flowRate);
        query.bindValue(8, sample.liquidLevel);
        query.bindValue(9, sample.status);
        query.bindValue(10, sample.timestamp.toString(Qt::ISODateWithMs));
        if (!query.exec()) {
            errorMessage = query.lastError().text();
            database.rollback();
            return false;
        }
    }
    if (!database.commit()) {
        errorMessage = database.lastError().text();
        database.rollback();
        return false;
    }
    return true;
}

QList<QStringList> DatabaseManager::recentSnapshots(int limit)
{
    QList<QStringList> rows;

    if (!database.isValid() || !database.isOpen()) {
        errorMessage = "数据库还没有打开";
        return rows;
    }

    const int safeLimit = qBound(1, limit, 500);
    QSqlQuery query(database);
    query.prepare(
        QString("SELECT device_name, motor_current, line_voltage, wellhead_pressure, "
                "temperature, stroke_count, flow_rate, liquid_level, status, created_at "
                "FROM oil_samples ORDER BY id DESC LIMIT %1")
            .arg(safeLimit)
    );

    if (!query.exec()) {
        errorMessage = query.lastError().text();
        return rows;
    }

    while (query.next()) {
        rows.append({
            query.value(0).toString(),
            query.value(1).toString(),
            query.value(2).toString(),
            query.value(3).toString(),
            query.value(4).toString(),
            query.value(5).toString(),
            query.value(6).toString(),
            query.value(7).toString(),
            query.value(8).toString(),
            query.value(9).toString()
        });
    }

    return rows;
}

QString DatabaseManager::lastError() const
{
    return errorMessage;
}
