/* SPDX-License-Identifier: GPL-2.0-or-later */
#include "circuitcatalog.h"

#include <iostream>

using namespace electrocad;

static int failures = 0;

static void expect(bool condition, const char *message)
{
    if (!condition) {
        std::cerr << "FAIL: " << message << '\n';
        ++failures;
    }
}

static CircuitDesign validDesign()
{
    CircuitDesign design;
    design.load.id = QStringLiteral("M1");
    design.load.description = QStringLiteral("Motor de 5,5 kW");
    design.load.power_w = 5500.0;
    design.load.power_factor = 0.85;
    design.load.efficiency = 0.90;
    design.load.supply = SupplySystem::ThreePhase400;
    design.load.is_motor = true;
    design.load.starting_factor = 6.0;

    design.cable.id = QStringLiteral("C-001");
    design.cable.from_id = QStringLiteral("Q1");
    design.cable.to_id = QStringLiteral("M1");
    design.cable.length_m = 35.0;
    design.cable.method = InstallationMethod::B1;

    design.protection.id = QStringLiteral("Q1");
    design.protection.description = QStringLiteral("Disjuntor motor");
    design.protection.rated_current_a = 16.0;
    return design;
}

int main()
{
    CircuitCatalog catalog;
    expect(catalog.add(QStringLiteral("CC-001"), validDesign()), "valid circuit is added");
    expect(!catalog.add(QStringLiteral("CC-001"), validDesign()), "duplicate id is rejected");

    CircuitDesign invalid = validDesign();
    invalid.load.power_w = 0.0;
    expect(!catalog.add(QStringLiteral("CC-002"), invalid), "invalid circuit is rejected");
    expect(catalog.entries().size() == 1, "catalog contains one valid circuit");

    const CircuitEntry *entry = catalog.entry(QStringLiteral("CC-001"));
    expect(entry != nullptr, "circuit can be found");
    expect(entry->result.suggested_cross_section_mm2 >= 2.5, "result has a valid section");

    CircuitDesign updated = validDesign();
    updated.cable.length_m = 200.0;
    expect(catalog.update(QStringLiteral("CC-001"), updated), "circuit can be updated");
    expect(!catalog.entry(QStringLiteral("CC-001"))->result.voltage_drop_ok,
           "updated circuit reports voltage-drop failure");

    const QJsonObject json = catalog.toJson();
    const CircuitCatalog restored = CircuitCatalog::fromJson(json);
    expect(restored.entries().size() == 1, "JSON round trip preserves circuit count");
    expect(restored.entry(QStringLiteral("CC-001")) != nullptr, "JSON round trip preserves id");
    expect(restored.entry(QStringLiteral("CC-001"))->result.suggested_cross_section_mm2 > 0.0,
           "JSON round trip recalculates result");

    expect(catalog.remove(QStringLiteral("CC-001")), "circuit can be removed");
    expect(catalog.entries().isEmpty(), "catalog is empty after removal");

    if (failures == 0) {
        std::cout << "circuit catalog tests passed\n";
        return 0;
    }

    std::cerr << failures << " circuit catalog test(s) failed\n";
    return 1;
}
