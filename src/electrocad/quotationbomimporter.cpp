/* SPDX-License-Identifier: GPL-2.0-or-later */
#include "quotationbomimporter.h"

#include <QCryptographicHash>
#include <QHash>
#include <QSet>
#include <cmath>
#include <limits>

namespace electrocad {
namespace {

bool fail(QString *error, const QString &message)
{
    if (error) *error = message;
    return false;
}

QString sourceKey(const BomLine &line)
{
    QStringList circuits = line.circuits;
    circuits.removeDuplicates();
    circuits.sort();
    const QByteArray identity = (line.category.trimmed() + QLatin1Char('\n')
        + line.description.trimmed() + QLatin1Char('\n')
        + line.unit.trimmed() + QLatin1Char('\n')
        + circuits.join(QLatin1Char('\n'))).toUtf8();
    return QString::fromLatin1(
        QCryptographicHash::hash(identity, QCryptographicHash::Sha256).toHex());
}

bool quantityMilliUnits(double quantity, qint64 *result)
{
    if (!result || !std::isfinite(quantity) || quantity <= 0.0) return false;
    const long double scaled = static_cast<long double>(quantity) * 1000.0L;
    if (scaled > static_cast<long double>(std::numeric_limits<qint64>::max()))
        return false;
    const long double rounded = std::floor(scaled + 0.5L);
    if (rounded < 1.0L || rounded > static_cast<long double>(std::numeric_limits<qint64>::max()))
        return false;
    *result = static_cast<qint64>(rounded);
    return true;
}

bool sameTechnicalData(const QuotationLine &line,
                       const BomLine &bom,
                       qint64 quantity,
                       const QString &key)
{
    QStringList circuits = bom.circuits;
    circuits.removeDuplicates();
    circuits.sort();
    return line.sourceBomKey == key
        && line.sourceBomCategory == bom.category.trimmed()
        && line.sourceBomCircuits == circuits
        && line.description == bom.description.trimmed()
        && line.unit == bom.unit.trimmed()
        && line.quantityMilliUnits == quantity;
}

} // namespace

bool QuotationBomImporter::synchronize(Quotation &quotation,
                                       const QVector<BomLine> &bomLines,
                                       QuotationBomImportResult *result,
                                       QString *error)
{
    if (!quotation.isValid(error)) return false;

    Quotation candidate = quotation;
    QHash<QString, qsizetype> importedByKey;
    QSet<QString> lineIds;
    for (qsizetype i = 0; i < candidate.lines.size(); ++i) {
        const QuotationLine &line = candidate.lines.at(i);
        lineIds.insert(line.id);
        if (!line.sourceBomKey.isEmpty()) {
            if (importedByKey.contains(line.sourceBomKey))
                return fail(error, QStringLiteral("Quotation contains duplicate BOM source keys."));
            importedByKey.insert(line.sourceBomKey, i);
        }
    }

    QSet<QString> incomingKeys;
    QuotationBomImportResult counts;
    for (const BomLine &bom : bomLines) {
        const QString description = bom.description.trimmed();
        const QString unit = bom.unit.trimmed();
        if (description.isEmpty() || unit.isEmpty() || bom.category.trimmed().isEmpty())
            return fail(error, QStringLiteral("BOM category, description and unit are required."));
        qint64 quantity = 0;
        if (!quantityMilliUnits(bom.quantity, &quantity))
            return fail(error, QStringLiteral("BOM quantity must be finite, positive and fit the quotation precision."));

        const QString key = sourceKey(bom);
        if (incomingKeys.contains(key))
            return fail(error, QStringLiteral("BOM contains duplicate source items; merge or distinguish them before importing."));
        incomingKeys.insert(key);

        QStringList circuits = bom.circuits;
        circuits.removeDuplicates();
        circuits.sort();

        const auto existing = importedByKey.constFind(key);
        if (existing != importedByKey.cend()) {
            QuotationLine &line = candidate.lines[existing.value()];
            if (sameTechnicalData(line, bom, quantity, key)) {
                ++counts.unchanged;
                continue;
            }
            line.description = description;
            line.unit = unit;
            line.quantityMilliUnits = quantity;
            line.sourceBomCategory = bom.category.trimmed();
            line.sourceBomCircuits = circuits;
            ++counts.updated;
            continue;
        }

        QuotationLine line;
        line.id = QStringLiteral("BOM-") + key.left(24);
        if (lineIds.contains(line.id))
            return fail(error, QStringLiteral("Generated BOM line id conflicts with an existing quotation line."));
        lineIds.insert(line.id);
        line.kind = QStringLiteral("material");
        line.description = description;
        line.unit = unit;
        line.quantityMilliUnits = quantity;
        line.sourceBomKey = key;
        line.sourceBomCategory = bom.category.trimmed();
        line.sourceBomCircuits = circuits;
        candidate.lines.append(line);
        importedByKey.insert(key, candidate.lines.size() - 1);
        ++counts.added;
    }

    for (const QuotationLine &line : candidate.lines) {
        if (!line.sourceBomKey.isEmpty() && !incomingKeys.contains(line.sourceBomKey))
            ++counts.retainedMissing;
    }
    if (!candidate.isValid(error)) return false;
    quotation = candidate;
    if (result) *result = counts;
    return true;
}

} // namespace electrocad
