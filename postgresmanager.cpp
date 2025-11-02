#include "postgresmanager.h"
#include <QDebug>

PostgresManager::PostgresManager(QObject* parent) : QObject(parent) {
    db = QSqlDatabase::addDatabase("QPSQL");
}

PostgresManager::~PostgresManager() {
    disconnect();
}

bool PostgresManager::connectToDatabase(const QString& host, int port, const QString& dbName,
                                      const QString& user, const QString& password) {
    db.setHostName(host);
    db.setPort(port);
    db.setDatabaseName(dbName);
    db.setUserName(user);
    db.setPassword(password);

    if (!db.open()) {
        qDebug() << "Database connection error:" << db.lastError().text();
        return false;
    }

    qDebug() << "Connected to database successfully";
    return true;
}

void PostgresManager::disconnect() {
    if (db.isOpen()) {
        db.close();
    }
}

bool PostgresManager::initializeSchema() {
    if (!db.isOpen()) return false;

    QSqlQuery query;
    QStringList tables = {
        "CREATE TABLE IF NOT EXISTS brands(id BIGSERIAL PRIMARY KEY, name TEXT UNIQUE NOT NULL)",
        "CREATE TABLE IF NOT EXISTS bodies(id BIGSERIAL PRIMARY KEY, brand_id BIGINT, model TEXT, chassis_code TEXT, year_from INTEGER, year_to INTEGER, label TEXT)",
        "CREATE TABLE IF NOT EXISTS engines(id BIGSERIAL PRIMARY KEY, body_id BIGINT, displacement_l NUMERIC(4,1), power_kw INTEGER, power_hp INTEGER, start_date DATE, end_date DATE, raw_text TEXT)"
    };

    for (const QString& table : tables) {
        if (!query.exec(table)) {
            qDebug() << "Error creating table:" << query.lastError().text();
            return false;
        }
    }

    return true;
}

bool PostgresManager::saveDataStore(const DataStore& dataStore) {
    if (!db.isOpen()) return false;

    QSqlQuery query;

    if (!db.transaction()) return false;

    for (const BrandRow& brand : dataStore.getBrands()) {
        query.prepare("INSERT INTO brands (name) VALUES (?) ON CONFLICT (name) DO NOTHING");
        query.addBindValue(brand.name);
        if (!query.exec()) {
            db.rollback();
            return false;
        }
    }

    for (const BodyRow& body : dataStore.getBodies()) {
        query.prepare("INSERT INTO bodies (brand_id, model, chassis_code, year_from, year_to, label) VALUES (?, ?, ?, ?, ?, ?)");
        query.addBindValue(body.brand_id);
        query.addBindValue(body.model);
        query.addBindValue(body.chassis_code);
        query.addBindValue(body.year_from);
        query.addBindValue(body.year_to);
        query.addBindValue(body.label);
        if (!query.exec()) {
            db.rollback();
            return false;
        }
    }

    for (const EngineRow& engine : dataStore.getEngines()) {
        query.prepare("INSERT INTO engines (body_id, displacement_l, power_kw, power_hp, start_date, end_date, raw_text) VALUES (?, ?, ?, ?, ?, ?, ?)");
        query.addBindValue(engine.body_id);
        query.addBindValue(engine.displacement_l);
        query.addBindValue(engine.power_kw);
        query.addBindValue(engine.power_hp);
        query.addBindValue(engine.start_date);
        query.addBindValue(engine.end_date);
        query.addBindValue(engine.raw_text);
        if (!query.exec()) {
            db.rollback();
            return false;
        }
    }

    if (!db.commit()) {
        db.rollback();
        return false;
    }

    return true;
}

bool PostgresManager::upsertBrands(const DataStore&, QMap<QString, int>&) { return true; }
bool PostgresManager::upsertBodies(const DataStore&, const QMap<QString, int>&, QMap<int, int>&) { return true; }
bool PostgresManager::upsertEngines(const DataStore&, const QMap<int, int>&) { return true; }
bool PostgresManager::insertEngineCodes(const DataStore&, const QMap<int, int>&) { return true; }
