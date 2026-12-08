/* SPDX-License-Identifier: GPL-2.0-or-later */
#include "circuitcatalog.h"

#include <QJsonDocument>
#include <QJsonValue>

namespace electrocad {

bool CircuitCatalog::add(const QString &id, const CircuitDesign &design)
{
    if (id.isEmpty() || contains(id) || !validate(design).isEmpty()) {
        return false;
    }

    entries_.append(evaluate(id, design));
    return true;
}

QString CircuitCatalog::addGenerated(const QString &kind,
                                     const CircuitDesign &design,
                                     IdentificationService &identifiers)
{
    if (!validate(design).isEmpty()) {
        return QString();
    }

    const QString id = identifiers.next(kind);
    if (!add(id, design)) {
        return QString();
    }

    return id;
}

bool CircuitCatalog::update(const QString &id, const CircuitDesign &design)
{
    if (id.isEmpty() || !contains(id) || !validate(design).isEmpty()) {
        return false;
    }

    for (CircuitEntry &entry : entries_) {
        if (entry.id == id) {
            entry = evaluate(id, design);
            return true;
        }
    }

    return false;
}

bool CircuitCatalog::remove(const QString &id)
{
    for (int index = 0; index < entries_.size(); ++index) {
        if (entries_.at(index).id == id) {
            entries_.removeAt(index);
            return true;
        }
    }

    return false;
}

void CircuitCatalog::clear()
{
    entries_.clear();
}

bool CircuitCatalog::contains(const QString &id) const
{
    for (const CircuitEntry &entry : entries_) {
        if (entry.id == id) {
            return true;
        }
    }

    return false;
}

const CircuitEntry *CircuitCatalog::entry(const QString &id) const
{
    for (const CircuitEntry &entry : entries_) {
        if (entry.id == id) {
            return &entry;
        }
    }

    return nullptr;
}

const QVector<CircuitEntry> &CircuitCatalog::entries() const noexcept
{
    return entries_;
}

QStringList CircuitCatalog::validate(const CircuitDesign &design)
{
    QStringList errors;

    if (design.load.id.trimmed().isEmpty()) {
        errors << QStringLiteral("A carga requer um identificador.");
    }
    if (design.cable.id.trimmed().isEmpty()) {
        errors << QStringLiteral("O cabo requer um identificador.");
    }
    if (design.protection.id.trimmed().isEmpty()) {
        errors << QStringLiteral("A proteção requer um identificador.");
    }
    if (design.load.power_w <= 0.0) {
        errors << QStringLiteral("A potência da carga deve ser positiva.");
    }
    if (design.load.power_factor <= 0.0 || design.load.power_factor > 1.0) {
        errors << QStringLiteral("O fator de potência deve estar entre 0 e 1.");
    }
    if (design.load.efficiency <= 0.0 || design.load.efficiency > 1.0) {
        errors << QStringLiteral("O rendimento deve estar entre 0 e 1.");
    }
    if (design.cable.length_m <= 0.0) {
        errors << QStringLiteral("O comprimento do cabo deve ser positivo.");
    }
    if (design.cable.cross_section_mm2 <= 0.0
        && design.cable.min_cross_section_mm2 <= 0.0) {
        errors << QStringLiteral("A secção do cabo deve ser positiva.");
    }
    if (design.protection.rated_current_a <= 0.0) {
        errors << QStringLiteral("A corrente nominal da proteção deve ser positiva.");
    }
    if (design.load.is_motor && design.load.starting_factor < 1.0) {
        errors << QStringLiteral("O fator de arranque do motor deve ser pelo menos 1.");
    }

    return errors;
}

CircuitEntry CircuitCatalog::evaluate(const QString &id, const CircuitDesign &design)
{
    CircuitEntry entry;
    entry.id = id;
    entry.design = design;
    entry.result = CircuitSizer::evaluate(design);
    return entry;
}

QJsonObject CircuitCatalog::toJson() const
{
    QJsonObject json;
    json.insert(QStringLiteral("version"), 1);

    QJsonArray circuits;
    for (const CircuitEntry &entry : entries_) {
        QJsonObject circuit;
        circuit.insert(QStringLiteral("id"), entry.id);

        QJsonObject load;
        load.insert(QStringLiteral("id"), entry.design.load.id);
        load.insert(QStringLiteral("description"), entry.design.load.description);
        load.insert(QStringLiteral("power_w"), entry.design.load.power_w);
        load.insert(QStringLiteral("power_factor"), entry.design.load.power_factor);
        load.insert(QStringLiteral("efficiency"), entry.design.load.efficiency);
        load.insert(QStringLiteral("supply"),
                    entry.design.load.supply == SupplySystem::ThreePhase400
                        ? QStringLiteral("three_phase_400")
                        : QStringLiteral("single_phase_230"));
        load.insert(QStringLiteral("is_motor"), entry.design.load.is_motor);
        load.insert(QStringLiteral("starting_factor"), entry.design.load.starting_factor);

        QJsonObject cable;
        cable.insert(QStringLiteral("id"), entry.design.cable.id);
        cable.insert(QStringLiteral("from_id"), entry.design.cable.from_id);
        cable.insert(QStringLiteral("to_id"), entry.design.cable.to_id);
        cable.insert(QStringLiteral("length_m"), entry.design.cable.length_m);
        cable.insert(QStringLiteral("cross_section_mm2"), entry.design.cable.cross_section_mm2);
        cable.insert(QStringLiteral("min_cross_section_mm2"), entry.design.cable.min_cross_section_mm2);
        cable.insert(QStringLiteral("ambient_temperature_c"), entry.design.cable.ambient_temperature_c);
        cable.insert(QStringLiteral("grouped_circuits"), entry.design.cable.grouped_circuits);

        QString method = QStringLiteral("B1");
        if (entry.design.cable.method == InstallationMethod::B2) {
            method = QStringLiteral("B2");
        } else if (entry.design.cable.method == InstallationMethod::C) {
            method = QStringLiteral("C");
        }
        cable.insert(QStringLiteral("method"), method);

        QJsonObject protection;
        protection.insert(QStringLiteral("id"), entry.design.protection.id);
        protection.insert(QStringLiteral("description"), entry.design.protection.description);
        protection.insert(QStringLiteral("rated_current_a"), entry.design.protection.rated_current_a);
        protection.insert(QStringLiteral("breaking_capacity_ka"), entry.design.protection.breaking_capacity_ka);
        protection.insert(QStringLiteral("curve"), entry.design.protection.curve);

        QJsonObject design;
        design.insert(QStringLiteral("load"), load);
        design.insert(QStringLiteral("cable"), cable);
        design.insert(QStringLiteral("protection"), protection);
        circuit.insert(QStringLiteral("design"), design);
        circuits.append(circuit);
    }

    json.insert(QStringLiteral("circuits"), circuits);
    return json;
}

CircuitCatalog CircuitCatalog::fromJson(const QJsonObject &json, bool *ok)
{
    CircuitCatalog catalog;
    if (ok) {
        *ok = false;
    }

    if (!json.contains(QStringLiteral("circuits"))
        || !json.value(QStringLiteral("circuits")).isArray()) {
        return catalog;
    }

    const QJsonArray circuits = json.value(QStringLiteral("circuits")).toArray();
    for (const QJsonValue &value : circuits) {
        if (!value.isObject()) {
            return catalog;
        }

        const QJsonObject circuit = value.toObject();
        const QString id = circuit.value(QStringLiteral("id")).toString();
        const QJsonObject designObject = circuit.value(QStringLiteral("design")).toObject();
        if (id.isEmpty() || designObject.isEmpty()) {
            return catalog;
        }

        const QJsonObject loadObject = designObject.value(QStringLiteral("load")).toObject();
        const QJsonObject cableObject = designObject.value(QStringLiteral("cable")).toObject();
        const QJsonObject protectionObject = designObject.value(QStringLiteral("protection")).toObject();

        CircuitDesign design;
        design.load.id = loadObject.value(QStringLiteral("id")).toString();
        design.load.description = loadObject.value(QStringLiteral("description")).toString();
        design.load.power_w = loadObject.value(QStringLiteral("power_w")).toDouble();
        design.load.power_factor = loadObject.value(QStringLiteral("power_factor")).toDouble(1.0);
        design.load.efficiency = loadObject.value(QStringLiteral("efficiency")).toDouble(1.0);
        design.load.supply = loadObject.value(QStringLiteral("supply")).toString() == QStringLiteral("three_phase_400")
            ? SupplySystem::ThreePhase400
            : SupplySystem::SinglePhase230;
        design.load.is_motor = loadObject.value(QStringLiteral("is_motor")).toBool();
        design.load.starting_factor = loadObject.value(QStringLiteral("starting_factor")).toDouble(1.0);

        design.cable.id = cableObject.value(QStringLiteral("id")).toString();
        design.cable.from_id = cableObject.value(QStringLiteral("from_id")).toString();
        design.cable.to_id = cableObject.value(QStringLiteral("to_id")).toString();
        design.cable.length_m = cableObject.value(QStringLiteral("length_m")).toDouble();
        design.cable.cross_section_mm2 = cableObject.value(QStringLiteral("cross_section_mm2")).toDouble();
        design.cable.min_cross_section_mm2 = cableObject.value(QStringLiteral("min_cross_section_mm2")).toDouble(2.5);
        design.cable.ambient_temperature_c = cableObject.value(QStringLiteral("ambient_temperature_c")).toDouble(30.0);
        design.cable.grouped_circuits = cableObject.value(QStringLiteral("grouped_circuits")).toInt(1);

        const QString method = cableObject.value(QStringLiteral("method")).toString();
        if (method == QStringLiteral("B2")) {
            design.cable.method = InstallationMethod::B2;
        } else if (method == QStringLiteral("C")) {
            design.cable.method = InstallationMethod::C;
        } else {
            design.cable.method = InstallationMethod::B1;
        }

        design.protection.id = protectionObject.value(QStringLiteral("id")).toString();
        design.protection.description = protectionObject.value(QStringLiteral("description")).toString();
        design.protection.rated_current_a = protectionObject.value(QStringLiteral("rated_current_a")).toDouble();
        design.protection.breaking_capacity_ka = protectionObject.value(QStringLiteral("breaking_capacity_ka")).toDouble();
        design.protection.curve = protectionObject.value(QStringLiteral("curve")).toString();

        if (!catalog.add(id, design)) {
            return catalog;
        }
    }

    if (ok) {
        *ok = true;
    }
    return catalog;
}

CircuitCatalog CircuitCatalog::fromJsonString(const QString &text, bool *ok)
{
    if (ok) {
        *ok = false;
    }

    const QJsonDocument document = QJsonDocument::fromJson(text.toUtf8());
    if (!document.isObject()) {
        return CircuitCatalog{};
    }

    return fromJson(document.object(), ok);
}

} // namespace electrocad
