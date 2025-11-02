#ifndef DATAMODELS_H
#define DATAMODELS_H

#include <QString>
#include <QDate>
#include <QList>
#include <QVector>

struct BrandRow {
    int id;
    QString name;

    BrandRow(int id = 0, const QString& name = QString()) : id(id), name(name) {}
};

struct BodyRow {
    int id;
    int brand_id;
    QString brand_name;
    QString model;
    QString chassis_code;
    int year_from;
    int year_to;
    QString label;

    BodyRow(int id = 0, int brand_id = 0, const QString& brand_name = QString(),
            const QString& model = QString(), const QString& chassis_code = QString(),
            int year_from = 0, int year_to = 0, const QString& label = QString())
        : id(id), brand_id(brand_id), brand_name(brand_name), model(model),
          chassis_code(chassis_code), year_from(year_from), year_to(year_to), label(label) {}
};

struct EngineRow {
    int id;
    int body_id;
    double displacement_l;
    int power_kw;
    int power_hp;
    QDate start_date;
    QDate end_date;
    QVector<QString> codes;
    QString raw_text;

    EngineRow(int id = 0, int body_id = 0, double displacement_l = 0.0,
              int power_kw = 0, int power_hp = 0, const QDate& start_date = QDate(),
              const QDate& end_date = QDate(), const QVector<QString>& codes = QVector<QString>(),
              const QString& raw_text = QString())
        : id(id), body_id(body_id), displacement_l(displacement_l), power_kw(power_kw),
          power_hp(power_hp), start_date(start_date), end_date(end_date), codes(codes), raw_text(raw_text) {}
};

#endif
