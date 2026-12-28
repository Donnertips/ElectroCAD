/* SPDX-License-Identifier: GPL-2.0-or-later */
#include "quotationmodel.h"

#include <QJsonArray>
#include <QSet>
#include <algorithm>
#include <cmath>
#include <limits>

namespace electrocad {
namespace {

bool fail(QString *error, const QString &message)
{
    if (error) *error = message;
    return false;
}

bool supportedKind(const QString &kind)
{
    static const QSet<QString> kinds{
        QStringLiteral("material"), QStringLiteral("labour"),
        QStringLiteral("travel"), QStringLiteral("service"),
        QStringLiteral("other")
    };
    return kinds.contains(kind);
}

bool roundedProduct(qint64 quantityMilli, qint64 unitPriceMinor, qint64 *result)
{
    if (!result || quantityMilli < 0 || unitPriceMinor < 0) return false;
    const qint64 wholeQuantity = quantityMilli / 1000;
    const qint64 fractionalQuantity = quantityMilli % 1000;
    const qint64 maximum = std::numeric_limits<qint64>::max();
    if (unitPriceMinor != 0 && wholeQuantity > maximum / unitPriceMinor) return false;

    const qint64 wholeAmount = wholeQuantity * unitPriceMinor;
    const qint64 fractionalWhole = (unitPriceMinor / 1000) * fractionalQuantity;
    const qint64 fractionalRemainder = (unitPriceMinor % 1000) * fractionalQuantity;
    const qint64 fractionalAmount = fractionalWhole + (fractionalRemainder + 500) / 1000;
    if (wholeAmount > maximum - fractionalAmount) return false;
    *result = wholeAmount + fractionalAmount;
    return true;
}

bool roundedBasisPoints(qint64 amount, int basisPoints, qint64 *result)
{
    if (!result || amount < 0 || basisPoints < 0 || basisPoints > 10000) return false;
    const qint64 whole = (amount / 10000) * basisPoints;
    const qint64 remainder = (amount % 10000) * basisPoints;
    const qint64 fraction = (remainder + 5000) / 10000;
    if (whole > std::numeric_limits<qint64>::max() - fraction) return false;
    *result = whole + fraction;
    return true;
}

bool multiplyDivideFloor(qint64 left, qint64 right, qint64 divisor, qint64 *result)
{
    if (!result || left < 0 || right < 0 || divisor <= 0
        || left > divisor || right > divisor) return false;

    qint64 quotient = 0;
    qint64 remainder = 0;
    for (int bit = 62; bit >= 0; --bit) {
        int carry = 0;
        if (remainder >= divisor - remainder) {
            remainder -= divisor - remainder;
            carry = 1;
        } else {
            remainder += remainder;
        }
        quotient = quotient * 2 + carry;

        if ((right & (qint64(1) << bit)) != 0 && left != 0) {
            if (remainder >= divisor - left) {
                remainder -= divisor - left;
                ++quotient;
            } else {
                remainder += left;
            }
        }
    }
    *result = quotient;
    return true;
}

bool addChecked(qint64 value, qint64 *total)
{
    if (!total || value < 0 || *total > std::numeric_limits<qint64>::max() - value) {
        return false;
    }
    *total += value;
    return true;
}

} // namespace

bool QuotationLine::isValid(QString *error) const
{
    if (id.trimmed().isEmpty()) return fail(error, QStringLiteral("Quotation line id is required."));
    if (!supportedKind(kind)) return fail(error, QStringLiteral("Unsupported quotation line kind."));
    if (description.trimmed().isEmpty()) return fail(error, QStringLiteral("Quotation line description is required."));
    if (unit.trimmed().isEmpty()) return fail(error, QStringLiteral("Quotation line unit is required."));
    if (quantityMilliUnits <= 0) return fail(error, QStringLiteral("Quotation quantity must be positive."));
    if (costUnitPriceMinor < 0 || saleUnitPriceMinor < 0)
        return fail(error, QStringLiteral("Quotation prices cannot be negative."));
    if (discountBasisPoints < 0 || discountBasisPoints > 10000)
        return fail(error, QStringLiteral("Line discount must be between 0 and 100 percent."));
    if (vatBasisPoints < 0 || vatBasisPoints > 10000)
        return fail(error, QStringLiteral("VAT rate must be between 0 and 100 percent."));
    qint64 ignored = 0;
    if (!roundedProduct(quantityMilliUnits, costUnitPriceMinor, &ignored)
        || !roundedProduct(quantityMilliUnits, saleUnitPriceMinor, &ignored))
        return fail(error, QStringLiteral("Quotation line amount exceeds the supported range."));
    return true;
}

QJsonObject QuotationLine::toJson() const
{
    return {
        {QStringLiteral("id"), id},
        {QStringLiteral("kind"), kind},
        {QStringLiteral("reference"), reference},
        {QStringLiteral("description"), description},
        {QStringLiteral("manufacturer"), manufacturer},
        {QStringLiteral("unit"), unit},
        {QStringLiteral("source_bom_key"), sourceBomKey},
        {QStringLiteral("source_bom_category"), sourceBomCategory},
        {QStringLiteral("source_bom_circuits"), QJsonArray::fromStringList(sourceBomCircuits)},
        {QStringLiteral("quantity_milli_units"), QString::number(quantityMilliUnits)},
        {QStringLiteral("cost_unit_price_minor"), QString::number(costUnitPriceMinor)},
        {QStringLiteral("sale_unit_price_minor"), QString::number(saleUnitPriceMinor)},
        {QStringLiteral("discount_basis_points"), discountBasisPoints},
        {QStringLiteral("vat_basis_points"), vatBasisPoints}
    };
}

bool QuotationLine::fromJson(const QJsonObject &json, QuotationLine *line, QString *error)
{
    if (!line) return fail(error, QStringLiteral("Quotation line destination is null."));
    const auto readInteger = [&](const QString &key, qint64 *value) {
        const QJsonValue item = json.value(key);
        if (!item.isString()) return false;
        bool ok = false;
        const qint64 number = item.toString().toLongLong(&ok, 10);
        if (!ok || number < 0) return false;
        *value = number;
        return true;
    };
    QuotationLine candidate;
    candidate.id = json.value(QStringLiteral("id")).toString();
    candidate.kind = json.value(QStringLiteral("kind")).toString();
    candidate.reference = json.value(QStringLiteral("reference")).toString();
    candidate.description = json.value(QStringLiteral("description")).toString();
    candidate.manufacturer = json.value(QStringLiteral("manufacturer")).toString();
    candidate.unit = json.value(QStringLiteral("unit")).toString();
    candidate.sourceBomKey = json.value(QStringLiteral("source_bom_key")).toString();
    candidate.sourceBomCategory = json.value(QStringLiteral("source_bom_category")).toString();
    const QJsonValue sourceCircuits = json.value(QStringLiteral("source_bom_circuits"));
    if (!sourceCircuits.isUndefined()) {
        if (!sourceCircuits.isArray())
            return fail(error, QStringLiteral("BOM source circuits must be an array."));
        for (const QJsonValue &circuit : sourceCircuits.toArray()) {
            if (!circuit.isString())
                return fail(error, QStringLiteral("BOM source circuit entries must be strings."));
            candidate.sourceBomCircuits.append(circuit.toString());
        }
    }
    if (candidate.sourceBomKey.isEmpty()
        && (!candidate.sourceBomCategory.isEmpty() || !candidate.sourceBomCircuits.isEmpty()))
        return fail(error, QStringLiteral("BOM source metadata requires a source key."));
    if (!readInteger(QStringLiteral("quantity_milli_units"), &candidate.quantityMilliUnits)
        || !readInteger(QStringLiteral("cost_unit_price_minor"), &candidate.costUnitPriceMinor)
        || !readInteger(QStringLiteral("sale_unit_price_minor"), &candidate.saleUnitPriceMinor)) {
        return fail(error, QStringLiteral("Quotation line monetary or quantity fields must be non-negative integers."));
    }
    const QJsonValue discount = json.value(QStringLiteral("discount_basis_points"));
    const QJsonValue vat = json.value(QStringLiteral("vat_basis_points"));
    if (!discount.isDouble() || !vat.isDouble()
        || std::floor(discount.toDouble()) != discount.toDouble()
        || std::floor(vat.toDouble()) != vat.toDouble()) {
        return fail(error, QStringLiteral("Quotation discount and VAT must be integer basis points."));
    }
    candidate.discountBasisPoints = discount.toInt(-1);
    candidate.vatBasisPoints = vat.toInt(-1);
    if (!candidate.isValid(error)) return false;
    *line = candidate;
    return true;
}

bool Quotation::isValid(QString *error) const
{
    if (id.trimmed().isEmpty()) return fail(error, QStringLiteral("Quotation id is required."));
    if (currencyCode.size() != 3 || currencyCode != currencyCode.toUpper())
        return fail(error, QStringLiteral("Currency must be a three-letter uppercase code."));
    if (discountBasisPoints < 0 || discountBasisPoints > 10000)
        return fail(error, QStringLiteral("Quotation discount must be between 0 and 100 percent."));
    QSet<QString> ids;
    for (const QuotationLine &line : lines) {
        if (!line.isValid(error)) return false;
        if (ids.contains(line.id)) return fail(error, QStringLiteral("Quotation line ids must be unique."));
        ids.insert(line.id);
    }
    return true;
}

bool Quotation::calculate(QuotationTotals *totals, QString *error) const
{
    if (!totals) return fail(error, QStringLiteral("Quotation totals destination is null."));
    if (!isValid(error)) return false;

    QuotationTotals result;
    QVector<qint64> lineNets;
    lineNets.reserve(lines.size());

    for (const QuotationLine &line : lines) {
        qint64 saleGross = 0, cost = 0, lineDiscount = 0;
        if (!roundedProduct(line.quantityMilliUnits, line.saleUnitPriceMinor, &saleGross)
            || !roundedProduct(line.quantityMilliUnits, line.costUnitPriceMinor, &cost)
            || !roundedBasisPoints(saleGross, line.discountBasisPoints, &lineDiscount)) {
            return fail(error, QStringLiteral("Quotation amount overflow."));
        }
        const qint64 net = saleGross - lineDiscount;
        if (!addChecked(saleGross, &result.salesSubtotalBeforeQuoteDiscountMinor)
            || !addChecked(lineDiscount, &result.lineDiscountMinor)
            || !addChecked(cost, &result.costSubtotalMinor)) {
            return fail(error, QStringLiteral("Quotation total overflow."));
        }
        lineNets.append(net);
    }

    qint64 lineNetTotal = 0;
    for (qint64 net : lineNets) {
        if (!addChecked(net, &lineNetTotal))
            return fail(error, QStringLiteral("Quotation net subtotal overflow."));
    }
    if (!roundedBasisPoints(lineNetTotal, discountBasisPoints, &result.quoteDiscountMinor))
        return fail(error, QStringLiteral("Quotation discount overflow."));

    qint64 allocatedDiscount = 0;
    qint64 vatTotal = 0;
    for (qsizetype i = 0; i < lines.size(); ++i) {
        qint64 allocated = 0;
        if (i + 1 == lines.size()) {
            allocated = result.quoteDiscountMinor - allocatedDiscount;
        } else if (lineNetTotal > 0) {
            if (!multiplyDivideFloor(result.quoteDiscountMinor, lineNets.at(i),
                                     lineNetTotal, &allocated)) {
                return fail(error, QStringLiteral("Could not allocate quotation discount."));
            }
        }
        allocatedDiscount += allocated;
        const qint64 taxable = lineNets.at(i) - allocated;
        qint64 tax = 0;
        if (!roundedBasisPoints(taxable, lines.at(i).vatBasisPoints, &tax)
            || !addChecked(tax, &vatTotal)) {
            return fail(error, QStringLiteral("Quotation VAT total overflow."));
        }
        const int vatRate = lines.at(i).vatBasisPoints;
        auto group = std::find_if(result.vatBreakdown.begin(), result.vatBreakdown.end(),
                                  [vatRate](const QuotationVatBreakdown &entry) {
                                      return entry.vatBasisPoints == vatRate;
                                  });
        if (group == result.vatBreakdown.end()) {
            result.vatBreakdown.append({vatRate, taxable, tax});
        } else if (!addChecked(taxable, &group->taxableMinor)
                   || !addChecked(tax, &group->vatMinor)) {
            return fail(error, QStringLiteral("Quotation VAT breakdown overflow."));
        }
    }
    std::sort(result.vatBreakdown.begin(), result.vatBreakdown.end(),
              [](const QuotationVatBreakdown &left, const QuotationVatBreakdown &right) {
                  return left.vatBasisPoints < right.vatBasisPoints;
              });

    result.netSubtotalMinor = lineNetTotal - result.quoteDiscountMinor;
    result.vatTotalMinor = vatTotal;
    if (result.netSubtotalMinor > std::numeric_limits<qint64>::max() - vatTotal)
        return fail(error, QStringLiteral("Quotation grand total overflow."));
    result.grandTotalMinor = result.netSubtotalMinor + vatTotal;
    result.grossMarginMinor = result.netSubtotalMinor - result.costSubtotalMinor;
    *totals = result;
    return true;
}

QJsonObject Quotation::toJson() const
{
    QJsonArray items;
    for (const QuotationLine &line : lines) items.append(line.toJson());
    return {
        {QStringLiteral("schema_version"), CurrentSchemaVersion},
        {QStringLiteral("id"), id},
        {QStringLiteral("currency_code"), currencyCode},
        {QStringLiteral("discount_basis_points"), discountBasisPoints},
        {QStringLiteral("lines"), items}
    };
}

bool Quotation::fromJson(const QJsonObject &json, Quotation *quotation, QString *error)
{
    if (!quotation) return fail(error, QStringLiteral("Quotation destination is null."));
    if (json.value(QStringLiteral("schema_version")).toInt(0) != CurrentSchemaVersion)
        return fail(error, QStringLiteral("Unsupported quotation schema version."));
    Quotation candidate;
    candidate.id = json.value(QStringLiteral("id")).toString();
    candidate.currencyCode = json.value(QStringLiteral("currency_code")).toString();
    const QJsonValue discount = json.value(QStringLiteral("discount_basis_points"));
    if (!discount.isDouble() || std::floor(discount.toDouble()) != discount.toDouble())
        return fail(error, QStringLiteral("Quotation discount must be integer basis points."));
    candidate.discountBasisPoints = discount.toInt(-1);
    const QJsonValue items = json.value(QStringLiteral("lines"));
    if (!items.isArray()) return fail(error, QStringLiteral("Quotation lines must be an array."));
    for (const QJsonValue &item : items.toArray()) {
        if (!item.isObject()) return fail(error, QStringLiteral("Quotation line entry must be an object."));
        QuotationLine line;
        if (!QuotationLine::fromJson(item.toObject(), &line, error)) return false;
        candidate.lines.append(line);
    }
    if (!candidate.isValid(error)) return false;
    *quotation = candidate;
    return true;
}

} // namespace electrocad
