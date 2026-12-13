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
    if (!value.isEmpty()) {
        const QChar first = value.at(0);
        if (first == QLatin1Char('=') || first == QLatin1Char('+')
            || first == QLatin1Char('-') || first == QLatin1Char('@')) {
            value.prepend(QLatin1Char('\''));
        }
    }
    const bool needsQuotes = value.contains(QLatin1Char(','))
        || value.contains(QLatin1Char('"'))
        || value.contains(QLatin1Char('\n'))
        || value.contains(QLatin1Char('\r'))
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

QString BillOfMaterials::toCsv(const QVector<BomLine> &lines)
{
    QString csv = QStringLiteral("Categoria,Descrição,Quantidade,Unidade,Circuitos\n");
    for (const BomLine &line : lines) {
        const int decimals = line.unit == QLatin1String("m") ? 2 : 0;
        csv += csvField(line.category) + QLatin1Char(',')
            + csvField(line.description) + QLatin1Char(',')
            + QString::number(line.quantity, 'f', decimals) + QLatin1Char(',')
            + csvField(line.unit) + QLatin1Char(',')
            + csvField(line.circuits.join(QStringLiteral("; "))) + QLatin1Char('\n');
    }
    return csv;
}

} // namespace electrocad
