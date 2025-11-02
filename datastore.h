#ifndef DATASTORE_H
#define DATASTORE_H

#include "datamodels.h"
#include <QMap>
#include <QVector>

class DataStore {
private:
    QVector<BrandRow> brands;
    QVector<BodyRow> bodies;
    QVector<EngineRow> engines;

    QMap<int, QVector<BodyRow>> brandIndex;
    QMap<int, QVector<EngineRow>> bodyIndex;

public:
    DataStore();
    void clear();

    const QVector<BrandRow>& getBrands() const { return brands; }
    const QVector<BodyRow>& getBodies() const { return bodies; }
    const QVector<EngineRow>& getEngines() const { return engines; }
    const QMap<int, QVector<BodyRow>>& getBrandIndex() const { return brandIndex; }
    const QMap<int, QVector<EngineRow>>& getBodyIndex() const { return bodyIndex; }

    void addBrand(const BrandRow& brand);
    void addBody(const BodyRow& body);
    void addEngine(const EngineRow& engine);

    void buildIndexes();

    QVector<BrandRow> getFilteredBrands(const QString& brandFilter, const QString& bodyFilter,
                                       const QString& codeFilter, const QDate& dateFrom, const QDate& dateTo) const;
    QVector<BodyRow> getFilteredBodies(int brandId, const QString& bodyFilter, const QString& codeFilter,
                                      const QDate& dateFrom, const QDate& dateTo) const;
    QVector<EngineRow> getFilteredEngines(int bodyId, const QString& codeFilter,
                                         const QDate& dateFrom, const QDate& dateTo) const;
};

#endif
