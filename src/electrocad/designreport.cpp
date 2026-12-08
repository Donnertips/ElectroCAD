/* SPDX-License-Identifier: GPL-2.0-or-later */
#include "designreport.h"

#include <QJsonArray>

namespace electrocad {

namespace {

QString supplyName(SupplySystem supply)
{
    return supply == SupplySystem::ThreePhase400
        ? QStringLiteral("Trifásico 400 V")
        : QStringLiteral("Monofásico 230 V");
}

QString methodName(InstallationMethod method)
{
    switch (method) {
    case InstallationMethod::B1:
        return QStringLiteral("B1");
    case InstallationMethod::B2:
        return QStringLiteral("B2");
    case InstallationMethod::C:
        return QStringLiteral("C");
    }

    return QStringLiteral("Desconhecido");
}

QString number(double value, int decimals = 2)
{
    return QString::number(value, 'f', decimals);
}

} // namespace

QJsonObject DesignReport::circuitToJson(const CircuitEntry &entry)
{
    QJsonObject json;
    json.insert(QStringLiteral("id"), entry.id);

    QJsonObject load;
    load.insert(QStringLiteral("id"), entry.design.load.id);
    load.insert(QStringLiteral("description"), entry.design.load.description);
    load.insert(QStringLiteral("power_w"), entry.design.load.power_w);
    load.insert(QStringLiteral("power_factor"), entry.design.load.power_factor);
    load.insert(QStringLiteral("efficiency"), entry.design.load.efficiency);
    load.insert(QStringLiteral("supply"), supplyName(entry.design.load.supply));
    load.insert(QStringLiteral("is_motor"), entry.design.load.is_motor);
    json.insert(QStringLiteral("load"), load);

    QJsonObject cable;
    cable.insert(QStringLiteral("id"), entry.design.cable.id);
    cable.insert(QStringLiteral("from"), entry.design.cable.from_id);
    cable.insert(QStringLiteral("to"), entry.design.cable.to_id);
    cable.insert(QStringLiteral("length_m"), entry.design.cable.length_m);
    cable.insert(QStringLiteral("method"), methodName(entry.design.cable.method));
    cable.insert(QStringLiteral("suggested_cross_section_mm2"), entry.result.suggested_cross_section_mm2);
    cable.insert(QStringLiteral("ampacity_a"), entry.result.cable_ampacity_a);
    json.insert(QStringLiteral("cable"), cable);

    QJsonObject protection;
    protection.insert(QStringLiteral("id"), entry.design.protection.id);
    protection.insert(QStringLiteral("description"), entry.design.protection.description);
    protection.insert(QStringLiteral("suggested_rating_a"), entry.result.suggested_breaker_a);
    protection.insert(QStringLiteral("coordinated"), entry.result.protection_ok);
    json.insert(QStringLiteral("protection"), protection);

    QJsonObject result;
    result.insert(QStringLiteral("design_current_a"), entry.result.design_current_a);
    result.insert(QStringLiteral("motor_starting_current_a"), entry.result.motor_starting_current_a);
    result.insert(QStringLiteral("voltage_drop_v"), entry.result.voltage_drop_v);
    result.insert(QStringLiteral("voltage_drop_percent"), entry.result.voltage_drop_percent);
    result.insert(QStringLiteral("voltage_drop_ok"), entry.result.voltage_drop_ok);

    QJsonArray warnings;
    for (const QString &warning : entry.result.warnings) {
        warnings.append(warning);
    }
    result.insert(QStringLiteral("warnings"), warnings);
    json.insert(QStringLiteral("result"), result);

    return json;
}

QString DesignReport::circuitToMarkdown(const CircuitEntry &entry)
{
    QString report;
    report += QStringLiteral("# Circuito %1\n\n").arg(entry.id);
    report += QStringLiteral("- Carga: **%1** (%2)\n").arg(entry.design.load.id, entry.design.load.description);
    report += QStringLiteral("- Alimentação: %1\n").arg(supplyName(entry.design.load.supply));
    report += QStringLiteral("- Corrente de projeto: %1 A\n").arg(number(entry.result.design_current_a));

    if (entry.design.load.is_motor) {
        report += QStringLiteral("- Corrente de arranque estimada: %1 A\n")
            .arg(number(entry.result.motor_starting_current_a));
    }

    report += QStringLiteral("- Cabo: **%1** de %2 m\n")
        .arg(entry.design.cable.id)
        .arg(number(entry.design.cable.length_m, 1));
    report += QStringLiteral("- Secção mínima calculada: %1 mm²\n")
        .arg(number(entry.result.suggested_cross_section_mm2, 1));
    report += QStringLiteral("- Ampacidade disponível: %1 A\n").arg(number(entry.result.cable_ampacity_a));
    report += QStringLiteral("- Proteção sugerida: %1 A\n").arg(number(entry.result.suggested_breaker_a, 0));
    report += QStringLiteral("- Queda de tensão: %1 V (%2 %)\n")
        .arg(number(entry.result.voltage_drop_v))
        .arg(number(entry.result.voltage_drop_percent));
    report += QStringLiteral("- Estado: %1\n\n")
        .arg(entry.result.protection_ok && entry.result.voltage_drop_ok
                 ? QStringLiteral("OK")
                 : QStringLiteral("Requer revisão"));

    if (!entry.result.warnings.isEmpty()) {
        report += QStringLiteral("## Avisos\n\n");
        for (const QString &warning : entry.result.warnings) {
            report += QStringLiteral("- %1\n").arg(warning);
        }
    }

    return report;
}

QJsonObject DesignReport::catalogToJson(const CircuitCatalog &catalog)
{
    QJsonObject json;
    json.insert(QStringLiteral("version"), 1);

    QJsonArray circuits;
    for (const CircuitEntry &entry : catalog.entries()) {
        circuits.append(circuitToJson(entry));
    }
    json.insert(QStringLiteral("circuits"), circuits);

    return json;
}

QString DesignReport::catalogToMarkdown(const CircuitCatalog &catalog)
{
    QString report = QStringLiteral("# Relatório de dimensionamento\n\n");

    for (const CircuitEntry &entry : catalog.entries()) {
        report += circuitToMarkdown(entry);
        report += QLatin1Char('\n');
    }

    return report;
}

QString DesignReport::toJsonText(const QJsonObject &json)
{
    return QJsonDocument(json).toJson(QJsonDocument::Indented);
}

} // namespace electrocad
