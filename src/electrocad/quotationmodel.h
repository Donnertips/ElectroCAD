/* SPDX-License-Identifier: GPL-2.0-or-later */
#pragma once

#include <QJsonObject>
#include <QString>
#include <QStringList>
#include <QVector>
#include <QtGlobal>

namespace electrocad {

// Prices are stored in the currency's minor unit (cents for EUR).
// Quantities are stored in thousandths to keep calculations deterministic.
struct QuotationLine {
    QString id;
    QString kind; // material, labour, travel, service, other
    QString reference;
    QString description;
    QString manufacturer;
    QString unit;
    // Stable technical origin for rows imported from the project BOM.
    QString sourceBomKey;
    QString sourceBomCategory;
    QStringList sourceBomCircuits;
    qint64 quantityMilliUnits = 1000;
    qint64 costUnitPriceMinor = 0;
    qint64 saleUnitPriceMinor = 0;
    int discountBasisPoints = 0;
    int vatBasisPoints = 2300;

    bool isValid(QString *error = nullptr) const;
    QJsonObject toJson() const;
    static bool fromJson(const QJsonObject &json,
                         QuotationLine *line,
                         QString *error = nullptr);
};

struct QuotationVatBreakdown {
    int vatBasisPoints = 0;
    qint64 taxableMinor = 0;
    qint64 vatMinor = 0;
};

struct QuotationTotals {
    QVector<QuotationVatBreakdown> vatBreakdown;
    qint64 costSubtotalMinor = 0;
    qint64 salesSubtotalBeforeQuoteDiscountMinor = 0;
    qint64 lineDiscountMinor = 0;
    qint64 quoteDiscountMinor = 0;
    qint64 netSubtotalMinor = 0;
    qint64 vatTotalMinor = 0;
    qint64 grandTotalMinor = 0;
    qint64 grossMarginMinor = 0;
};

class Quotation final {
public:
    static constexpr int CurrentSchemaVersion = 1;

    QString id;
    QString currencyCode = QStringLiteral("EUR");
    int discountBasisPoints = 0;
    QVector<QuotationLine> lines;

    bool isValid(QString *error = nullptr) const;
    bool calculate(QuotationTotals *totals, QString *error = nullptr) const;
    QJsonObject toJson() const;
    static bool fromJson(const QJsonObject &json,
                         Quotation *quotation,
                         QString *error = nullptr);
};

} // namespace electrocad
