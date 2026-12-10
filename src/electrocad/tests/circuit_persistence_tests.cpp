/* SPDX-License-Identifier: GPL-2.0-or-later */
#include "circuitassignmentstore.h"

#include <QDir>
#include <QJsonArray>
#include <QTemporaryDir>

#include <cstdlib>
#include <iostream>

using namespace electrocad;

#define CHECK(condition) \
    do { \
        if (!(condition)) { \
            std::cerr << "FAILED: " #condition " line " << __LINE__ << std::endl; \
            return EXIT_FAILURE; \
        } \
    } while (false)

static CircuitAssignment sample(const QString &circuitId)
{
    CircuitAssignment a;
    a.circuit_id = circuitId;
    a.protection_id = QStringLiteral("QF1");
    a.protection_terminal.component_id = "QF1";
    a.protection_terminal.terminal_id = "2";
    a.load_id = QStringLiteral("M1");
    a.load_description = QStringLiteral("Motor da bomba");
    a.load_terminal.component_id = "M1";
    a.load_terminal.terminal_id = "U";
    a.load.power_w = 2200.0;
    a.load.power_factor = 0.85;
    a.load.efficiency = 0.9;
    a.load.supply = SupplySystem::ThreePhase400;
    a.load.is_motor = true;
    a.load.starting_factor = 6.0;
    a.cable.length_m = 25.0;
    a.cable.cross_section_mm2 = 2.5;
    a.cable.method = InstallationMethod::C;
    a.cable.grouped_circuits = 2;
    a.protection.rated_current_a = 10.0;
    a.protection.breaking_capacity_ka = 6.0;
    a.protection.curve = QStringLiteral("C");
    return a;
}

int main()
{
    QVector<CircuitAssignment> original;
    original.append(sample(QStringLiteral("C1")));
    original.append(sample(QStringLiteral("C2")));

    bool ok = false;
    const QVector<CircuitAssignment> loaded =
        CircuitAssignmentStore::fromJsonString(CircuitAssignmentStore::toJsonString(original), &ok);
    CHECK(ok);
    CHECK(loaded.size() == 2);
    CHECK(loaded.at(0).circuit_id == QStringLiteral("C1"));
    CHECK(loaded.at(0).protection_terminal.component_id == "QF1");
    CHECK(loaded.at(0).load_terminal.terminal_id == "U");
    CHECK(loaded.at(0).load.supply == SupplySystem::ThreePhase400);
    CHECK(loaded.at(0).load.is_motor);
    CHECK(loaded.at(0).cable.method == InstallationMethod::C);
    CHECK(loaded.at(0).cable.grouped_circuits == 2);
    CHECK(loaded.at(0).protection.curve == QStringLiteral("C"));
    CHECK(loaded.at(1).circuit_id == QStringLiteral("C2"));

    QTemporaryDir directory;
    CHECK(directory.isValid());
    const QString path = directory.filePath(QStringLiteral("circuits.json"));
    CHECK(CircuitAssignmentStore::saveToFile(path, original));
    ok = false;
    const QVector<CircuitAssignment> reopened = CircuitAssignmentStore::loadFromFile(path, &ok);
    CHECK(ok);
    CHECK(reopened.size() == 2);
    CHECK(reopened.at(1).load.power_w == 2200.0);

    ok = false;
    const QVector<CircuitAssignment> legacy = CircuitAssignmentStore::fromJson(QJsonObject{}, &ok);
    CHECK(ok);
    CHECK(legacy.isEmpty());

    QJsonObject future = CircuitAssignmentStore::toJson(original);
    future.insert(QStringLiteral("version"), 99);
    ok = true;
    CircuitAssignmentStore::fromJson(future, &ok);
    CHECK(!ok);

    QJsonObject wrongType;
    wrongType.insert(QStringLiteral("version"), 2);
    wrongType.insert(QStringLiteral("assignments"), 5);
    ok = true;
    CircuitAssignmentStore::fromJson(wrongType, &ok);
    CHECK(!ok);

    // Schema versions must be integral JSON numbers, not values that
    // happen to fall back to the legacy version through toInt().
    for (const QJsonValue invalidVersion : {
             QJsonValue(1.5), QJsonValue(QStringLiteral("2")),
             QJsonValue(true), QJsonValue(0)}) {
        QJsonObject malformedVersion = CircuitAssignmentStore::toJson(original);
        malformedVersion.insert(QStringLiteral("version"), invalidVersion);
        ok = true;
        CircuitAssignmentStore::fromJson(malformedVersion, &ok);
        CHECK(!ok);
    }

    QVector<CircuitAssignment> duplicated;
    duplicated.append(sample(QStringLiteral("C1")));
    duplicated.append(sample(QStringLiteral("C1")));
    ok = true;
    CircuitAssignmentStore::fromJson(CircuitAssignmentStore::toJson(duplicated), &ok);
    CHECK(!ok);

    QVector<CircuitAssignment> invalid;
    CircuitAssignment bad = sample(QStringLiteral("C3"));
    bad.load_terminal.terminal_id.clear();
    invalid.append(bad);
    ok = true;
    CircuitAssignmentStore::fromJson(CircuitAssignmentStore::toJson(invalid), &ok);
    CHECK(!ok);

    ok = true;
    CircuitAssignmentStore::fromJsonString(QStringLiteral("{not json"), &ok);
    CHECK(!ok);

    return EXIT_SUCCESS;
}
