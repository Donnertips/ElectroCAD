/* SPDX-License-Identifier: GPL-2.0-or-later */
#include "labelcatalog.h"

namespace electrocad {

namespace {

QString csvField(const QString &value)
{
    QString escaped = value;
    escaped.replace(QLatin1Char('"'), QStringLiteral("\"\""));
    return QLatin1Char('"') + escaped + QLatin1Char('"');
}

QString supplyText(SupplySystem supply)
{
    return supply == SupplySystem::ThreePhase400
        ? QStringLiteral("400 V AC")
        : QStringLiteral("230 V AC");
}

} // namespace

QVector<LabelRecord> LabelCatalog::fromCircuit(const CircuitDesign &design,
                                               const CircuitDesignResult &result)
{
    QVector<LabelRecord> records;
    const QString voltage = supplyText(design.load.supply);
    const QString section = QString::number(result.suggested_cross_section_mm2, 'f', 1);

    LabelRecord protection;
    protection.type = QStringLiteral("PROTECTION");
    protection.identifier = design.protection.id;
    protection.description = design.protection.description;
    protection.function = QStringLiteral("Proteção");
    protection.voltage = voltage;
    records.append(protection);

    LabelRecord load;
    load.type = QStringLiteral("LOAD");
    load.identifier = design.load.id;
    load.description = design.load.description;
    load.origin = design.protection.id;
    load.destination = design.load.id;
    load.cable = design.cable.id;
    load.function = design.load.is_motor ? QStringLiteral("Motor") : QStringLiteral("Carga");
    load.voltage = voltage;
    records.append(load);

    LabelRecord cable;
    cable.type = QStringLiteral("CABLE");
    cable.identifier = design.cable.id;
    cable.description = QStringLiteral("Cabo de alimentação");
    cable.origin = design.protection.id;
    cable.destination = design.load.id;
    cable.cross_section = section;
    cable.function = design.load.is_motor ? QStringLiteral("Alimentação motor") : QStringLiteral("Alimentação");
    cable.voltage = voltage;
    records.append(cable);

    const int conductor_count = design.load.supply == SupplySystem::ThreePhase400 ? 4 : 3;
    for (int index = 1; index <= conductor_count; ++index) {
        const QString conductor_id = QStringLiteral("%1.%2").arg(design.cable.id).arg(index);

        LabelRecord conductor;
        conductor.type = QStringLiteral("CONDUCTOR");
        conductor.identifier = conductor_id;
        conductor.description = QStringLiteral("Condutor %1").arg(index);
        conductor.origin = design.protection.id;
        conductor.destination = design.load.id;
        conductor.cable = design.cable.id;
        conductor.conductor = conductor_id;
        conductor.cross_section = section;
        conductor.function = index <= 3 ? QStringLiteral("Fase") : QStringLiteral("Neutro");
        conductor.voltage = voltage;
        records.append(conductor);
    }

    return records;
}

QString LabelCatalog::toCsv(const QVector<LabelRecord> &records)
{
    QString csv = QStringLiteral(
        "type,identifier,description,origin,destination,cable,conductor,cross_section,function,voltage,quantity\n");

    for (const LabelRecord &r : records) {
        const QStringList fields = {
            csvField(r.type), csvField(r.identifier), csvField(r.description),
            csvField(r.origin), csvField(r.destination), csvField(r.cable),
            csvField(r.conductor), csvField(r.cross_section), csvField(r.function),
            csvField(r.voltage), QString::number(r.quantity)
        };
        csv += fields.join(QLatin1Char(',')) + QLatin1Char('\n');
    }

    return csv;
}

} // namespace electrocad
