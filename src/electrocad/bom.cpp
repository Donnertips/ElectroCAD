/* SPDX-License-Identifier: GPL-2.0-or-later */
#include "bom.h"

#include <QMap>
#include <QSet>

namespace electrocad {
namespace {

struct Entry {
    BomLine line;
    QSet<QString> circuits;
};

QString shortNumber(double value)
{
    return QString::number(value, 'g', 6);
}

void addLine(QMap<QString, Entry> &entries,
             int order,
             const QString &category,
             const QString &description,
             double quantity,
             const QString &unit,
             const QString &circuit)
{
    const QString key = QStringLiteral("%1|%2").arg(order).arg(description);
    Entry &entry = entries[key];
    if (entry.line.description.isEmpty()) {
        entry.line.category = category;
        entry.line.description = description;
        entry.line.unit = unit;
    }
    entry.line.quantity += quantity;
    if (!circuit.isEmpty()) {
        entry.circuits.insert(circuit);
    }
}

QString csvField(const QString &raw)
{
    QString value = raw;
    // Spreadsheet applications may ignore leading whitespace before a
    // formula marker. Inspect the first non-whitespace character, but keep
    // the original field content intact for display.
    qsizetype firstContent = 0;
    while (firstContent < value.size() && value.at(firstContent).isSpace()) {
        ++firstContent;
    }
    if (firstContent < value.size()) {
        const QChar first = value.at(firstContent);
        if (first == QLatin1Char('=') || first == QLatin1Char('+')
            || first == QLatin1Char('-') || first == QLatin1Char('@')) {
            value.prepend(QLatin1Char('\''));
        }
    }
    const bool needsQuotes = value.contains(QLatin1Char(','))
        || value.contains(QLatin1Char('"'))
        || value.contains(QLatin1Char('\n'))
        || value.contains(QLatin1Char('\r'))
        || value.contains(QLatin1Char('\t'))
        || value.contains(QLatin1Char(';'));
    if (!needsQuotes) {
        return value;
    }
    value.replace(QLatin1Char('"'), QStringLiteral("\"\""));
    return QLatin1Char('"') + value + QLatin1Char('"');
}

} // namespace

QVector<BomLine> BillOfMaterials::fromAssignments(const QVector<CircuitAssignment> &assignments)
{
    QMap<QString, Entry> entries;

    for (const CircuitAssignment &assignment : assignments) {
        const QString circuit = assignment.circuit_id.trimmed();

        if (assignment.cable.length_m > 0.0) {
            const QString cable = assignment.cable.cross_section_mm2 > 0.0
                ? QStringLiteral("Cabo %1 mm²").arg(shortNumber(assignment.cable.cross_section_mm2))
                : QStringLiteral("Cabo (secção por definir)");
            addLine(entries, 0, QStringLiteral("Cabo"), cable,
                    assignment.cable.length_m, QStringLiteral("m"), circuit);
        }

        QString protection;
        if (assignment.protection.rated_current_a > 0.0) {
            protection = QStringLiteral("Proteção %1 A")
                             .arg(shortNumber(assignment.protection.rated_current_a));
            if (assignment.protection.breaking_capacity_ka > 0.0) {
                protection += QStringLiteral(", %1 kA")
                                  .arg(shortNumber(assignment.protection.breaking_capacity_ka));
            }
            const QString curve = assignment.protection.curve.trimmed();
            if (!curve.isEmpty()) {
                protection += QStringLiteral(", curva %1").arg(curve);
            }
        } else {
            protection = QStringLiteral("Proteção (calibre por definir)");
        }
        addLine(entries, 1, QStringLiteral("Proteção"), protection,
                1.0, QStringLiteral("un"), circuit);

        QString name = assignment.load_description.trimmed();
        if (name.isEmpty()) {
            name = assignment.load_id.trimmed();
        }
        if (name.isEmpty()) {
            name = QStringLiteral("Carga");
        }
        if (assignment.load.power_w > 0.0) {
            name += QStringLiteral(", %1 W").arg(shortNumber(assignment.load.power_w));
        }
        addLine(entries, 2, QStringLiteral("Carga"), name,
                1.0, QStringLiteral("un"), circuit);
    }

    QVector<BomLine> lines;
    for (auto it = entries.cbegin(); it != entries.cend(); ++it) {
        BomLine line = it.value().line;
        QStringList circuits;
        for (const QString &id : it.value().circuits) {
            circuits.append(id);
        }
        circuits.sort();
        line.circuits = circuits;
        lines.append(line);
    }
    return lines;
}

QString BillOfMaterials::toCsv(const QVector<BomLine> &lines, CsvDelimiter delimiterKind)
{
    const bool semicolon = delimiterKind == CsvDelimiter::Semicolon;
    const QChar delimiter = QLatin1Char(semicolon ? ';' : ',');

    const QStringList header = {
        QStringLiteral("Categoria"), QStringLiteral("Descrição"),
        QStringLiteral("Quantidade"), QStringLiteral("Unidade"),
        QStringLiteral("Circuitos")
    };
    QString csv = header.join(delimiter) + QLatin1Char('\n');

    for (const BomLine &line : lines) {
        const int decimals = line.unit == QLatin1String("m") ? 2 : 0;
        QString quantity = QString::number(line.quantity, 'f', decimals);
        if (semicolon) {
            quantity.replace(QLatin1Char('.'), QLatin1Char(','));
        }
        const QStringList fields = {
            csvField(line.category),
            csvField(line.description),
            quantity,
            csvField(line.unit),
            csvField(line.circuits.join(QStringLiteral("; ")))
        };
        csv += fields.join(delimiter) + QLatin1Char('\n');
    }
    return csv;
}

QByteArray BillOfMaterials::toBytes(const QVector<BomLine> &lines,
                                    const LabelExportOptions &options)
{
    QByteArray bytes;
    if (options.utf8_bom) {
        bytes.append("\xEF\xBB\xBF", 3);
    }
    bytes.append(toCsv(lines, options.delimiter).toUtf8());
    return bytes;
}

} // namespace electrocad
