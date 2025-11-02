#include "jsonparser.h"
#include <QFile>
#include <QJsonDocument>
#include <QJsonObject>
#include <QJsonArray>
#include <QJsonValue>
#include <QDebug>
#include <QRandomGenerator>

JsonParser::JsonParser(QObject* parent) : QObject(parent) {
    setupRegexPatterns();
}

void JsonParser::setupRegexPatterns() {
    bodyRegex.setPattern(QStringLiteral("^\\s*([A-Za-zА-Яа-я0-9\\s]+)\\s*\\(?([A-Za-zА-Яа-я0-9\\s]*)\\)?\\s*(\\d{2,4})?\\s*-?\\s*(\\d{2,4})?\\s*$"));
    engineRegex.setPattern(QStringLiteral("(\\d{1,2}[.,]\\d)\\s*\\(?([^)]+)\\)?\\s*(\\d+)кВт/(\\d+)лс\\s*(\\d{2})\\.(\\d{4})\\s*-\\s*(\\d{2})?\\.?(\\d{4})?"));
    numericDispRegex.setPattern(QStringLiteral("(\\d{1,2}[.,]\\d)"));
    codesInParensRegex.setPattern(QStringLiteral("\\(([^)]+)\\)"));
    datesFallbackRegex.setPattern(QStringLiteral("(\\d{2})\\.(\\d{4})\\s*[-—–]\\s*(\\d{2})\\.(\\d{4})"));
    datesOpenEndRegex.setPattern(QStringLiteral("(\\d{2})\\.(\\d{4})\\s*[-—–]\\s*$"));
}

bool JsonParser::parseFile(const QString& filePath, DataStore& dataStore) {
    QFile file(filePath);
    if (!file.open(QIODevice::ReadOnly | QIODevice::Text)) {
        qDebug() << "Cannot open file:" << filePath;
        return false;
    }

    QByteArray jsonData = file.readAll();
    file.close();

    QJsonParseError parseError;
    QJsonDocument doc = QJsonDocument::fromJson(jsonData, &parseError);

    if (parseError.error != QJsonParseError::NoError) {
        qDebug() << "JSON parse error:" << parseError.errorString() << "at offset:" << parseError.offset;
        return false;
    }

    if (doc.isNull()) {
        qDebug() << "Invalid JSON document";
        return false;
    }

    dataStore.clear();

    if (doc.isArray()) {
        return parsePartsArray(doc.array(), dataStore);
    } else {
        qDebug() << "Expected JSON array at root level";
        return false;
    }
}

bool JsonParser::parsePartsArray(const QJsonArray& partsArray, DataStore& dataStore) {
    int brandId = 1;
    int bodyId = 1;
    int engineId = 1;
    QMap<QString, int> brandMap; // Для отслеживания ID брендов

    for (const QJsonValue& partValue : partsArray) {
        if (!partValue.isObject()) continue;

        QJsonObject partObj = partValue.toObject();

        // Проверяем наличие applicability
        if (!partObj.contains("applicability") || !partObj["applicability"].isObject()) {
            continue;
        }

        QJsonObject applicability = partObj["applicability"].toObject();

        // Обрабатываем каждый бренд в applicability
        for (auto itBrand = applicability.begin(); itBrand != applicability.end(); ++itBrand) {
            QString brandName = itBrand.key();
            QJsonObject brandObj = itBrand.value().toObject();

            // Добавляем бренд если его ещё нет
            if (!brandMap.contains(brandName)) {
                dataStore.addBrand(BrandRow(brandId, brandName));
                brandMap[brandName] = brandId;
                brandId++;
            }

            int currentBrandId = brandMap[brandName];

            // Обрабатываем модели (кузова) бренда
            for (auto itBody = brandObj.begin(); itBody != brandObj.end(); ++itBody) {
                QString bodyLabel = itBody.key();
                QJsonArray enginesArray = itBody.value().toArray();

                // Парсим информацию о кузове
                ParsedBody parsedBody = parseBodyLabel(bodyLabel, brandName);

                // Добавляем кузов
                dataStore.addBody(BodyRow(bodyId, currentBrandId, brandName,
                                        parsedBody.model, parsedBody.chassis,
                                        parsedBody.yearFrom, parsedBody.yearTo,
                                        bodyLabel));

                // Обрабатываем двигатели для этого кузова
                for (const QJsonValue& engineValue : enginesArray) {
                    if (engineValue.isString()) {
                        QString engineText = engineValue.toString();
                        ParsedEngine parsedEngine = parseEngineLine(engineText);

                        dataStore.addEngine(EngineRow(engineId, bodyId,
                                                    parsedEngine.displacement_l,
                                                    parsedEngine.power_kw,
                                                    parsedEngine.power_hp,
                                                    parsedEngine.start_date,
                                                    parsedEngine.end_date,
                                                    parsedEngine.codes,
                                                    engineText));

                        engineId++;
                    }
                }

                bodyId++;
            }
        }
    }

    dataStore.buildIndexes();

    qDebug() << "Parsed successfully:"
             << dataStore.getBrands().size() << "brands,"
             << dataStore.getBodies().size() << "bodies,"
             << dataStore.getEngines().size() << "engines";

    return true;
}

JsonParser::ParsedBody JsonParser::parseBodyLabel(const QString& label, const QString& brandName) {
    ParsedBody result;
    result.label = label;

    // Упрощённый парсинг названия модели
    // Пример: "AUDI A2 (8Z0) 00-05"
    QRegularExpressionMatch match = bodyRegex.match(label);
    if (match.hasMatch()) {
        result.model = match.captured(1).trimmed();
        result.chassis = match.captured(2).trimmed();

        QString yearFromStr = match.captured(3);
        QString yearToStr = match.captured(4);

        result.yearFrom = yearFromStr.toInt();
        result.yearTo = yearToStr.isEmpty() ? result.yearFrom : yearToStr.toInt();

        // Корректируем годы если они короткие (00 -> 2000)
        if (result.yearFrom < 100) {
            result.yearFrom = yyToYyyy(result.yearFrom);
        }
        if (result.yearTo < 100) {
            result.yearTo = yyToYyyy(result.yearTo);
        }
    } else {
        // Если не удалось распарсить, используем упрощённый вариант
        result.model = label;
        result.chassis = "";
        result.yearFrom = 2000;
        result.yearTo = 2010;
    }

    return result;
}

JsonParser::ParsedEngine JsonParser::parseEngineLine(const QString& raw) {
    ParsedEngine result;
    result.raw_text = raw;

    // Пример: "1.4 (AUA, BBY) 55кВт/75лс 02.2000-08.2005"
    QRegularExpressionMatch match = engineRegex.match(raw);

    if (match.hasMatch()) {
        // Объём двигателя
        QString dispStr = match.captured(1).replace(',', '.');
        result.displacement_l = dispStr.toDouble();

        // Коды двигателя
        QString codesStr = match.captured(2);
        if (!codesStr.isEmpty()) {
            result.codes = codesStr.split(',', Qt::SkipEmptyParts);
            for (QString& code : result.codes) {
                code = code.trimmed();
            }
        } else {
            result.codes = QVector<QString>{"UNKNOWN"};
        }

        // Мощность
        result.power_kw = match.captured(3).toInt();
        result.power_hp = match.captured(4).toInt();

        // Даты
        int startMonth = match.captured(5).toInt();
        int startYear = match.captured(6).toInt();
        QString endMonthStr = match.captured(7);
        QString endYearStr = match.captured(8);

        result.start_date = QDate(startYear, startMonth, 1);

        if (!endYearStr.isEmpty()) {
            int endMonth = endMonthStr.isEmpty() ? 12 : endMonthStr.toInt();
            int endYear = endYearStr.toInt();
            result.end_date = QDate(endYear, endMonth, 1);
        } else {
            // Если дата окончания не указана, используем текущую дату
            result.end_date = QDate::currentDate();
        }
    } else {
        // Если не удалось распарсить, используем значения по умолчанию
        result.displacement_l = 2.0;
        result.power_kw = 100;
        result.power_hp = 136;
        result.start_date = QDate(2000, 1, 1);
        result.end_date = QDate(2010, 12, 1);
        result.codes = QVector<QString>{"UNKNOWN"};

        // Пытаемся извлечь объём
        QRegularExpressionMatch dispMatch = numericDispRegex.match(raw);
        if (dispMatch.hasMatch()) {
            QString dispStr = dispMatch.captured(1).replace(',', '.');
            result.displacement_l = dispStr.toDouble();
        }
    }

    return result;
}

int JsonParser::yyToYyyy(int yy) {
    return (yy < 100) ? ((yy >= 80) ? 1900 + yy : 2000 + yy) : yy;
}

QMap<QString, QMap<QString, QVector<QString>>> JsonParser::collectApplicabilityStructs(const QJsonDocument& doc) {
    QMap<QString, QMap<QString, QVector<QString>>> result;
    Q_UNUSED(doc)
    return result;
}

// Остальные методы оставляем пустыми
bool JsonParser::parseJsonObject(const QJsonObject&, DataStore&) { return false; }
bool JsonParser::parseJsonArray(const QJsonArray&, DataStore&) { return false; }
bool JsonParser::parseModernFormat(const QJsonObject&, DataStore&) { return false; }
bool JsonParser::parseLegacyFormat(const QJsonObject&, DataStore&) { return false; }
bool JsonParser::createTestData(DataStore&) { return false; }
