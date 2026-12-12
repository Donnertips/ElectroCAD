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

QString csvField(const QString &value)
{
    if (!value.contains(QLatin1Char(',')) && !value.contains(QLatin1Char('"'))
        && !value.contains(QLatin1Char('\n')) && !value.contains(QLatin1Char('\r'))) {
        return value;
    }

    QString escaped = value;
    escaped.replace(QLatin1Char('"'), QStringLiteral("\"\""));
    return QLatin1Char('"') + escaped + QLatin1Char('"');
}

} // namespace

QJsonObject DesignReport::circuitToJson(const CircuitEntry &entry)
{
    QJsonObject json;
    json.insert(QStringLiteral("id"), entry.id);
    json.insert(QStringLiteral("engineering_status"), QStringLiteral("preliminary_review_required"));
    json.insert(QStringLiteral("short_circuit_verified"), false);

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
    protection.insert(QStringLiteral("installed_rating_a"), entry.design.protection.rated_current_a);
    protection.insert(QStringLiteral("suggested_rating_a"), entry.result.suggested_breaker_a);
    protection.insert(QStringLiteral("current_coordination_ok"), entry.result.protection_ok);
    protection.insert(QStringLiteral("coordinated"), entry.result.protection_ok); // Backward-compatible alias.
    protection.insert(QStringLiteral("short_circuit_verified"), false);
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
    report += QStringLiteral("> Relatório preliminar de apoio à engenharia. Requer revisão técnica independente; não é certificação nem verificação normativa completa.\n\n");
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
    report += QStringLiteral("- Proteção instalada: %1 A\n").arg(number(entry.design.protection.rated_current_a, 0));
    report += QStringLiteral("- Corrente nominal padrão sugerida: %1 A\n").arg(number(entry.result.suggested_breaker_a, 0));
    report += QStringLiteral("- Coordenação básica Ib ≤ In ≤ Iz: %1\n")
        .arg(entry.result.protection_ok ? QStringLiteral("OK") : QStringLiteral("Requer revisão"));
    report += QStringLiteral("- Queda de tensão: %1 V (%2 %)\n")
        .arg(number(entry.result.voltage_drop_v))
        .arg(number(entry.result.voltage_drop_percent));
    report += QStringLiteral("- Estado: revisão técnica obrigatória (resultado preliminar)\n\n");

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
    QString report = QStringLiteral("# Relatório preliminar de dimensionamento\n\n")
        + QStringLiteral("> Os resultados não substituem a verificação completa segundo as normas e condições reais de instalação.\n\n");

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

CircuitCatalog DesignReport::catalogFromAssignments(const ElectricalModel &model,
                                                    const QVector<CircuitAssignment> &assignments,
                                                    QStringList *errors)
{
    CircuitCatalog catalog;

    for (const CircuitAssignment &assignment : assignments) {
        bool ok = false;
        QString error;
        const CircuitDesign design = TopologyCircuitMapper::createDesign(
            model, assignment, &ok, &error);

        if (!ok) {
            if (errors) {
                errors->append(QStringLiteral("%1: %2").arg(assignment.circuit_id, error));
            }
            continue;
        }

        if (!catalog.add(assignment.circuit_id, design)) {
            if (errors) {
                errors->append(QStringLiteral("%1: circuito rejeitado pelo catálogo")
                                   .arg(assignment.circuit_id));
            }
        }
    }

    return catalog;
}

QString DesignReport::catalogToCsv(const CircuitCatalog &catalog)
{
    QString csv = QStringLiteral(
        "circuit_id,load_id,cable_id,length_m,cross_section_mm2,ampacity_a,"
        "installed_protection_a,suggested_breaker_a,design_current_a,voltage_drop_percent,status,warnings\n");

    for (const CircuitEntry &entry : catalog.entries()) {
        const QStringList fields{
            csvField(entry.id),
            csvField(entry.design.load.id),
            csvField(entry.design.cable.id),
            number(entry.design.cable.length_m, 1),
            number(entry.result.suggested_cross_section_mm2, 1),
            number(entry.result.cable_ampacity_a),
            number(entry.design.protection.rated_current_a, 0),
            number(entry.result.suggested_breaker_a, 0),
            number(entry.result.design_current_a),
            number(entry.result.voltage_drop_percent),
            QStringLiteral("PRELIMINARY_REVIEW_REQUIRED"),
            csvField(entry.result.warnings.join(QStringLiteral(" | ")))
        };
        csv += fields.join(QLatin1Char(','));
        csv += QLatin1Char('\n');
    }

    return csv;
}

} // namespace electrocad
