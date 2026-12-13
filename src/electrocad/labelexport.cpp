/* SPDX-License-Identifier: GPL-2.0-or-later */
#include "labelexport.h"

#include "circuitdesign.h"

#include <QSet>
#include <QStringList>

namespace electrocad {
namespace {

QString typeName(const QString &type)
{
    if (type == QLatin1String("PROTECTION")) {
        return QStringLiteral("Proteção");
    }
    if (type == QLatin1String("LOAD")) {
        return QStringLiteral("Carga");
    }
    if (type == QLatin1String("CABLE")) {
        return QStringLiteral("Cabo");
    }
    if (type == QLatin1String("CONDUCTOR")) {
        return QStringLiteral("Condutor");
    }
    return type;
}

QString neutralise(QString value)
{
    if (!value.isEmpty()) {
        const QChar first = value.at(0);
        if (first == QLatin1Char('=') || first == QLatin1Char('+')
            || first == QLatin1Char('-') || first == QLatin1Char('@')) {
            value.prepend(QLatin1Char('\''));
        }
    }
    return value;
}

QString field(const QString &raw, const QChar delimiter)
{
    QString value = neutralise(raw);
    const bool needsQuotes = value.contains(delimiter)
        || value.contains(QLatin1Char('"'))
        || value.contains(QLatin1Char('\n'))
        || value.contains(QLatin1Char('\r'));
    if (!needsQuotes) {
        return value;
    }
    value.replace(QLatin1Char('"'), QStringLiteral("\"\""));
    return QLatin1Char('"') + value + QLatin1Char('"');
}

} // namespace

QVector<LabelRecord> LabelExport::fromAssignments(const QVector<CircuitAssignment> &assignments)
{
    QVector<LabelRecord> records;
    QSet<QString> seen;

    for (const CircuitAssignment &assignment : assignments) {
        CircuitDesign design;
        design.load = assignment.load;
        design.cable = assignment.cable;
        design.protection = assignment.protection;
        const CircuitDesignResult result = CircuitSizer::evaluate(design);

        const bool hasInstalledSection = assignment.cable.cross_section_mm2 > 0.0;
        const QString installedSection =
            QString::number(assignment.cable.cross_section_mm2, 'f', 1);

        const QVector<LabelRecord> circuitRecords = LabelCatalog::fromCircuit(design, result);
        for (LabelRecord record : circuitRecords) {
            if (record.identifier.trimmed().isEmpty()) {
                continue;
            }
            if (hasInstalledSection
                && (record.type == QLatin1String("CABLE")
                    || record.type == QLatin1String("CONDUCTOR"))) {
                record.cross_section = installedSection;
            }
            if (record.description.trimmed().isEmpty()) {
                record.description = record.function;
            }
            const QString key = record.type + QLatin1Char('|') + record.identifier
                + QLatin1Char('|') + record.origin + QLatin1Char('|') + record.destination;
            if (seen.contains(key)) {
                continue;
            }
            seen.insert(key);
            records.append(record);
        }
    }
    return records;
}

QString LabelExport::labelText(const LabelRecord &record)
{
    if (record.type == QLatin1String("CONDUCTOR")
        && !record.origin.isEmpty() && !record.destination.isEmpty()) {
        return QStringLiteral("%1 %2->%3")
            .arg(record.identifier, record.origin, record.destination);
    }
    return record.identifier;
}

QString LabelExport::toCsv(const QVector<LabelRecord> &records, CsvDelimiter delimiterKind)
{
    const bool semicolon = delimiterKind == CsvDelimiter::Semicolon;
    const QChar delimiter = QLatin1Char(semicolon ? ';' : ',');
    const QString lineEnd = QStringLiteral("\r\n");

    const QStringList header = {
        QStringLiteral("Tipo"), QStringLiteral("Identificador"),
        QStringLiteral("Texto da etiqueta"), QStringLiteral("Descrição"),
        QStringLiteral("Origem"), QStringLiteral("Destino"), QStringLiteral("Cabo"),
        QStringLiteral("Condutor"), QStringLiteral("Secção (mm²)"),
        QStringLiteral("Função"), QStringLiteral("Tensão"), QStringLiteral("Quantidade")
    };
    QString csv = header.join(delimiter) + lineEnd;

    for (const LabelRecord &record : records) {
        QString section = record.cross_section;
        if (semicolon) {
            section.replace(QLatin1Char('.'), QLatin1Char(','));
        }
        const QStringList fields = {
            field(typeName(record.type), delimiter),
            field(record.identifier, delimiter),
            field(labelText(record), delimiter),
            field(record.description, delimiter),
            field(record.origin, delimiter),
            field(record.destination, delimiter),
            field(record.cable, delimiter),
            field(record.conductor, delimiter),
            field(section, delimiter),
            field(record.function, delimiter),
            field(record.voltage, delimiter),
            QString::number(record.quantity)
        };
        csv += fields.join(delimiter) + lineEnd;
    }
    return csv;
}

QByteArray LabelExport::toBytes(const QVector<LabelRecord> &records,
                                const LabelExportOptions &options)
{
    QByteArray bytes;
    if (options.utf8_bom) {
        bytes.append("\xEF\xBB\xBF", 3);
    }
    bytes.append(toCsv(records, options.delimiter).toUtf8());
    return bytes;
}

} // namespace electrocad
