#include "datastore.h"
#include <QDebug>

DataStore::DataStore() {
    clear();
}

void DataStore::clear() {
    brands.clear();
    bodies.clear();
    engines.clear();
    brandIndex.clear();
    bodyIndex.clear();
}

void DataStore::addBrand(const BrandRow& brand) {
    brands.append(brand);
}

void DataStore::addBody(const BodyRow& body) {
    bodies.append(body);
}

void DataStore::addEngine(const EngineRow& engine) {
    engines.append(engine);
}

void DataStore::buildIndexes() {
    brandIndex.clear();
    bodyIndex.clear();

    for (const BodyRow& body : bodies) {
        brandIndex[body.brand_id].append(body);
    }

    for (const EngineRow& engine : engines) {
        bodyIndex[engine.body_id].append(engine);
    }
}

QVector<BrandRow> DataStore::getFilteredBrands(const QString& brandFilter, const QString& bodyFilter,
                                             const QString& codeFilter, const QDate& dateFrom, const QDate& dateTo) const {
    QVector<BrandRow> result;

    for (const BrandRow& brand : brands) {
        // Фильтр по названию бренда
        if (!brandFilter.isEmpty() && brandFilter != "— Все —") {
            if (brand.name != brandFilter) {
                continue;
            }
        }
        result.append(brand);
    }

    return result;
}

QVector<BodyRow> DataStore::getFilteredBodies(int brandId, const QString& bodyFilter, const QString& codeFilter,
                                            const QDate& dateFrom, const QDate& dateTo) const {
    QVector<BodyRow> result;

    for (const BodyRow& body : bodies) {
        // Фильтр по brandId
        if (brandId != -1 && body.brand_id != brandId) {
            continue;
        }

        // Фильтр по модели/названию кузова
        if (!bodyFilter.isEmpty() && bodyFilter != "— Все —") {
            if (!body.model.contains(bodyFilter, Qt::CaseInsensitive) &&
                !body.label.contains(bodyFilter, Qt::CaseInsensitive)) {
                continue;
            }
        }

        result.append(body);
    }
    return result;
}

QVector<EngineRow> DataStore::getFilteredEngines(int bodyId, const QString& codeFilter,
                                               const QDate& dateFrom, const QDate& dateTo) const {
    QVector<EngineRow> result;

    for (const EngineRow& engine : engines) {
        // Фильтр по bodyId
        if (bodyId != -1 && engine.body_id != bodyId) {
            continue;
        }

        // Фильтр по кодам двигателя
        if (!codeFilter.isEmpty() && codeFilter != "— Любой —") {
            bool codeFound = false;
            for (const QString& code : engine.codes) {
                if (code.contains(codeFilter, Qt::CaseInsensitive)) {
                    codeFound = true;
                    break;
                }
            }
            if (!codeFound) {
                continue;
            }
        }

        // Фильтр по датам
        if (dateFrom.isValid() && engine.start_date < dateFrom) {
            continue;
        }
        if (dateTo.isValid() && engine.end_date > dateTo) {
            continue;
        }

        result.append(engine);
    }
    return result;
}
