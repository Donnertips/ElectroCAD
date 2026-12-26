/* SPDX-License-Identifier: GPL-2.0-or-later */
#include "labelcatalog.h"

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

int main()
{
    CircuitDesign design;
    design.load.id = QStringLiteral("M1");
    design.load.description = QStringLiteral("Motor de 5,5 kW");
    design.load.power_w = 5500.0;
    design.load.power_factor = 0.85;
    design.load.efficiency = 0.90;
    design.load.supply = SupplySystem::ThreePhase400;
    design.load.is_motor = true;

    design.cable.id = QStringLiteral("C-001");
    design.cable.from_id = QStringLiteral("Q1");
    design.cable.to_id = QStringLiteral("M1");
    design.cable.length_m = 35.0;

    design.protection.id = QStringLiteral("Q1");
    design.protection.description = QStringLiteral("Disjuntor motor");
    design.protection.rated_current_a = 16.0;

    const CircuitDesignResult result = CircuitSizer::evaluate(design);
    const QVector<LabelRecord> records = LabelCatalog::fromCircuit(design, result);

    expect(records.size() == 7, "three-phase circuit produces seven labels");
    expect(records.first().identifier == QStringLiteral("Q1"), "protection label is first");

    const QString csv = LabelCatalog::toCsv(records);
    expect(csv.startsWith(QStringLiteral("type,identifier,description")), "CSV header present");
    expect(csv.contains(QStringLiteral("\"C-001.1\"")), "first conductor label present");
    expect(csv.contains(QStringLiteral("\"C-001.4\"")), "fourth conductor label present");
    expect(csv.contains(QStringLiteral("\"2.5\"")), "cross-section present");
    expect(csv.count(QLatin1Char('\n')) == 8, "header plus seven rows");

    if (failures == 0) {
        std::cout << "label export tests passed\n";
        return 0;
    }

    std::cerr << failures << " label export test(s) failed\n";
    return 1;
}
