#ifndef POSTGRESMANAGER_H
#define POSTGRESMANAGER_H

#include "datastore.h"
#include <QObject>
#include <QtSql>
#include <QMap>

class PostgresManager : public QObject {
    Q_OBJECT

public:
    PostgresManager(QObject* parent = nullptr);
    ~PostgresManager();

    bool connectToDatabase(const QString& host, int port, const QString& dbName,
                          const QString& user, const QString& password);
    void disconnect();

    bool saveDataStore(const DataStore& dataStore);
    bool initializeSchema();

private:
    QSqlDatabase db;

    bool upsertBrands(const DataStore& dataStore, QMap<QString, int>& brandMap);
    bool upsertBodies(const DataStore& dataStore, const QMap<QString, int>& brandMap, QMap<int, int>& bodyMap);
    bool upsertEngines(const DataStore& dataStore, const QMap<int, int>& bodyMap);
    bool insertEngineCodes(const DataStore& dataStore, const QMap<int, int>& bodyMap);
};

#endif
