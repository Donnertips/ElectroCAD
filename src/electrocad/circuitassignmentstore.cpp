/* SPDX-License-Identifier: GPL-2.0-or-later */
#include "circuitassignmentstore.h"

#include <QFile>
#include <QJsonArray>
#include <QJsonDocument>
#include <QSaveFile>

namespace electrocad {

namespace {

QJsonObject terminalToJson(const TerminalRef &terminal)
{
    QJsonObject json;
    json.insert(QStringLiteral("component_id"), QString::fromStdString(terminal.component_id));
    json.insert(QStringLiteral("terminal_id"), QString::fromStdString(terminal.terminal_id));
    return json;
}

bool terminalFromJson(const QJsonValue &value, TerminalRef *terminal)
{
    if (!value.isObject()) {
        return false;
    }
    const QJsonObject json = value.toObject();
    const QString component = json.value(QStringLiteral("component_id")).toString();
    const QString id = json.value(QStringLiteral("terminal_id")).toString();
    if (component.isEmpty() || id.isEmpty()) {
        return false;
    }
    terminal->component_id = component.toStdString();
    terminal->terminal_id = id.toStdString();
    return true;
}

QString methodToString(InstallationMethod method)
{
    if (method == InstallationMethod::B2) {
        return QStringLiteral("B2");
    }
    if (method == InstallationMethod::C) {
        return QStringLiteral("C");
    }
    return QStringLiteral("B1");
}

InstallationMethod methodFromString(const QString &text)
{
    if (text == QStringLiteral("B2")) {
        return InstallationMethod::B2;
    }
    if (text == QStringLiteral("C")) {
        return InstallationMethod::C;
    }
    return InstallationMethod::B1;
}

QJsonObject assignmentToJson(const CircuitAssignment &a)
{
    QJsonObject load;
    load.insert(QStringLiteral("id"), a.load.id);
    load.insert(QStringLiteral("description"), a.load.description);
    load.insert(QStringLiteral("power_w"), a.load.power_w);
    load.insert(QStringLiteral("power_factor"), a.load.power_factor);
    load.insert(QStringLiteral("efficiency"), a.load.efficiency);
    load.insert(QStringLiteral("supply"),
                a.load.supply == SupplySystem::ThreePhase400
                    ? QStringLiteral("three_phase_400")
                    : QStringLiteral("single_phase_230"));
    load.insert(QStringLiteral("is_motor"), a.load.is_motor);
    load.insert(QStringLiteral("starting_factor"), a.load.starting_factor);
    load.insert(QStringLiteral("neutral_required"), a.load.neutral_required);

    QJsonObject cable;
    cable.insert(QStringLiteral("id"), a.cable.id);
    cable.insert(QStringLiteral("from_id"), a.cable.from_id);
    cable.insert(QStringLiteral("to_id"), a.cable.to_id);
    cable.insert(QStringLiteral("length_m"), a.cable.length_m);
    cable.insert(QStringLiteral("cross_section_mm2"), a.cable.cross_section_mm2);
    cable.insert(QStringLiteral("min_cross_section_mm2"), a.cable.min_cross_section_mm2);
    cable.insert(QStringLiteral("ambient_temperature_c"), a.cable.ambient_temperature_c);
    cable.insert(QStringLiteral("grouped_circuits"), a.cable.grouped_circuits);
    cable.insert(QStringLiteral("method"), methodToString(a.cable.method));

    QJsonObject protection;
    protection.insert(QStringLiteral("id"), a.protection.id);
    protection.insert(QStringLiteral("description"), a.protection.description);
    protection.insert(QStringLiteral("rated_current_a"), a.protection.rated_current_a);
    protection.insert(QStringLiteral("breaking_capacity_ka"), a.protection.breaking_capacity_ka);
    protection.insert(QStringLiteral("curve"), a.protection.curve);

    QJsonObject json;
    json.insert(QStringLiteral("circuit_id"), a.circuit_id);
    json.insert(QStringLiteral("protection_id"), a.protection_id);
    json.insert(QStringLiteral("protection_terminal"), terminalToJson(a.protection_terminal));
    json.insert(QStringLiteral("load_id"), a.load_id);
    json.insert(QStringLiteral("load_description"), a.load_description);
    json.insert(QStringLiteral("load_terminal"), terminalToJson(a.load_terminal));
    json.insert(QStringLiteral("load"), load);
    json.insert(QStringLiteral("cable"), cable);
    json.insert(QStringLiteral("protection"), protection);
    return json;
}

bool assignmentFromJson(const QJsonValue &value, CircuitAssignment *a)
{
    if (!value.isObject()) {
        return false;
    }
    const QJsonObject json = value.toObject();

    a->circuit_id = json.value(QStringLiteral("circuit_id")).toString();
    a->protection_id = json.value(QStringLiteral("protection_id")).toString();
    a->load_id = json.value(QStringLiteral("load_id")).toString();
    a->load_description = json.value(QStringLiteral("load_description")).toString();

    if (!terminalFromJson(json.value(QStringLiteral("protection_terminal")), &a->protection_terminal)
        || !terminalFromJson(json.value(QStringLiteral("load_terminal")), &a->load_terminal)) {
        return false;
    }

    const QJsonObject load = json.value(QStringLiteral("load")).toObject();
    a->load.id = load.value(QStringLiteral("id")).toString();
    a->load.description = load.value(QStringLiteral("description")).toString();
    a->load.power_w = load.value(QStringLiteral("power_w")).toDouble();
    a->load.power_factor = load.value(QStringLiteral("power_factor")).toDouble(1.0);
    a->load.efficiency = load.value(QStringLiteral("efficiency")).toDouble(1.0);
    a->load.supply = load.value(QStringLiteral("supply")).toString() == QStringLiteral("three_phase_400")
        ? SupplySystem::ThreePhase400
        : SupplySystem::SinglePhase230;
    a->load.is_motor = load.value(QStringLiteral("is_motor")).toBool();
    a->load.starting_factor = load.value(QStringLiteral("starting_factor")).toDouble(1.0);
    // Optional for backwards compatibility with assignments saved before
    // neutral conductor selection was persisted.
    a->load.neutral_required = load.value(QStringLiteral("neutral_required")).toBool(false);

    const QJsonObject cable = json.value(QStringLiteral("cable")).toObject();
    a->cable.id = cable.value(QStringLiteral("id")).toString();
    a->cable.from_id = cable.value(QStringLiteral("from_id")).toString();
    a->cable.to_id = cable.value(QStringLiteral("to_id")).toString();
    a->cable.length_m = cable.value(QStringLiteral("length_m")).toDouble();
    a->cable.cross_section_mm2 = cable.value(QStringLiteral("cross_section_mm2")).toDouble();
    a->cable.min_cross_section_mm2 = cable.value(QStringLiteral("min_cross_section_mm2")).toDouble(2.5);
    a->cable.ambient_temperature_c = cable.value(QStringLiteral("ambient_temperature_c")).toDouble(30.0);
    a->cable.grouped_circuits = cable.value(QStringLiteral("grouped_circuits")).toInt(1);
    a->cable.method = methodFromString(cable.value(QStringLiteral("method")).toString());

    const QJsonObject protection = json.value(QStringLiteral("protection")).toObject();
    a->protection.id = protection.value(QStringLiteral("id")).toString();
    a->protection.description = protection.value(QStringLiteral("description")).toString();
    a->protection.rated_current_a = protection.value(QStringLiteral("rated_current_a")).toDouble();
    a->protection.breaking_capacity_ka = protection.value(QStringLiteral("breaking_capacity_ka")).toDouble();
    a->protection.curve = protection.value(QStringLiteral("curve")).toString();

    return !a->circuit_id.trimmed().isEmpty()
        && TopologyCircuitMapper::validate(*a).isEmpty();
}

} // namespace

QJsonObject CircuitAssignmentStore::toJson(const QVector<CircuitAssignment> &assignments)
{
    QJsonArray array;
    for (const CircuitAssignment &assignment : assignments) {
        array.append(assignmentToJson(assignment));
    }

    QJsonObject json;
    json.insert(QStringLiteral("version"), kSchemaVersion);
    json.insert(QStringLiteral("assignments"), array);
    return json;
}

QVector<CircuitAssignment> CircuitAssignmentStore::fromJson(const QJsonObject &json, bool *ok)
{
    QVector<CircuitAssignment> result;
    if (ok) {
        *ok = false;
    }

    // Missing version is the legacy v1 representation. When present,
    // require an actual integral JSON number: QJsonValue::toInt(fallback)
    // silently accepts strings and non-integral numbers via its fallback.
    if (json.contains(QStringLiteral("version"))) {
        const QJsonValue versionValue = json.value(QStringLiteral("version"));
        if (!versionValue.isDouble()) {
            return QVector<CircuitAssignment>{};
        }
        const double versionNumber = versionValue.toDouble();
        if (versionNumber < 1.0
            || versionNumber > static_cast<double>(kSchemaVersion)
            || versionNumber != static_cast<double>(static_cast<int>(versionNumber))) {
            return QVector<CircuitAssignment>{};
        }
    }

    if (!json.contains(QStringLiteral("assignments"))) {
        if (ok) {
            *ok = true;
        }
        return result;
    }

    const QJsonValue value = json.value(QStringLiteral("assignments"));
    if (!value.isArray()) {
        return QVector<CircuitAssignment>{};
    }

    for (const QJsonValue &item : value.toArray()) {
        CircuitAssignment assignment;
        if (!assignmentFromJson(item, &assignment)) {
            return QVector<CircuitAssignment>{};
        }
        for (const CircuitAssignment &existing : result) {
            if (existing.circuit_id == assignment.circuit_id) {
                return QVector<CircuitAssignment>{};
            }
        }
        result.append(assignment);
    }

    if (ok) {
        *ok = true;
    }
    return result;
}

QString CircuitAssignmentStore::toJsonString(const QVector<CircuitAssignment> &assignments)
{
    return QString::fromUtf8(QJsonDocument(toJson(assignments)).toJson(QJsonDocument::Indented));
}

QVector<CircuitAssignment> CircuitAssignmentStore::fromJsonString(const QString &text, bool *ok)
{
    if (ok) {
        *ok = false;
    }
    const QJsonDocument document = QJsonDocument::fromJson(text.toUtf8());
    if (!document.isObject()) {
        return QVector<CircuitAssignment>{};
    }
    return fromJson(document.object(), ok);
}

bool CircuitAssignmentStore::saveToFile(const QString &path,
                                        const QVector<CircuitAssignment> &assignments)
{
    QSaveFile file(path);
    if (!file.open(QIODevice::WriteOnly)) {
        return false;
    }
    file.write(toJsonString(assignments).toUtf8());
    return file.commit();
}

QVector<CircuitAssignment> CircuitAssignmentStore::loadFromFile(const QString &path, bool *ok)
{
    if (ok) {
        *ok = false;
    }
    QFile file(path);
    if (!file.open(QIODevice::ReadOnly)) {
        return QVector<CircuitAssignment>{};
    }
    return fromJsonString(QString::fromUtf8(file.readAll()), ok);
}

} // namespace electrocad
