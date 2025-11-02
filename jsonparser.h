#ifndef JSONPARSER_H
#define JSONPARSER_H

#include "datastore.h"
#include <QObject>
#include <QRegularExpression>
#include <QJsonDocument>

class JsonParser : public QObject {
    Q_OBJECT

public:
    JsonParser(QObject* parent = nullptr);
    bool parseFile(const QString& filePath, DataStore& dataStore);

private:
    QRegularExpression bodyRegex;
    QRegularExpression engineRegex;
    QRegularExpression numericDispRegex;
    QRegularExpression codesInParensRegex;
    QRegularExpression datesFallbackRegex;
    QRegularExpression datesOpenEndRegex;

    struct ParsedBody {
        QString model;
        QString chassis;
        int yearFrom;
        int yearTo;
        QString label;

        ParsedBody() : yearFrom(0), yearTo(0) {}
    };

    struct ParsedEngine {
        double displacement_l;
        int power_kw;
        int power_hp;
        QVector<QString> codes;
        QDate start_date;
        QDate end_date;
        QString raw_text;

        ParsedEngine() : displacement_l(0.0), power_kw(0), power_hp(0) {}
    };

    bool parsePartsArray(const QJsonArray& partsArray, DataStore& dataStore);
    bool parseJsonObject(const QJsonObject& root, DataStore& dataStore);
    bool parseJsonArray(const QJsonArray& array, DataStore& dataStore);
    bool parseModernFormat(const QJsonObject& root, DataStore& dataStore);
    bool parseLegacyFormat(const QJsonObject& root, DataStore& dataStore);
    bool createTestData(DataStore& dataStore);

    ParsedBody parseBodyLabel(const QString& label, const QString& brandName);
    ParsedEngine parseEngineLine(const QString& raw);
    int yyToYyyy(int yy);
    QMap<QString, QMap<QString, QVector<QString>>> collectApplicabilityStructs(const QJsonDocument& doc);
    void setupRegexPatterns();
};

#endif
