/* SPDX-License-Identifier: GPL-2.0-or-later */
#include "circuitdesign.h"

#include <QtMath>

#include <iostream>
#include <limits>

using namespace electrocad;

static int failures = 0;

static void expect(bool condition, const char *message)
{
    if (!condition) {
        std::cerr << "FAIL: " << message << '\n';
        ++failures;
    }
}

static void expectNear(double actual, double expected, double tolerance, const char *message)
{
    expect(qAbs(actual - expected) <= tolerance, message);
}

static CircuitDesign motorDesign(double length_m)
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
    design.cable.length_m = length_m;
    design.cable.method = InstallationMethod::B1;

    design.protection.id = QStringLiteral("Q1");
    design.protection.description = QStringLiteral("Disjuntor motor");
    design.protection.rated_current_a = 16.0;
    return design;
}

int main()
{
    const CircuitDesign design = motorDesign(35.0);

    const double current = CircuitSizer::designCurrent(design.load);
    expectNear(current, 10.38, 0.05, "three-phase motor design current");
    expectNear(CircuitSizer::motorStartingCurrent(design.load), current * 6.0, 0.01,
               "motor starting current");

    const CircuitDesignResult result = CircuitSizer::evaluate(design);
    expectNear(result.suggested_cross_section_mm2, 2.5, 0.001, "minimum power cable section");
    expectNear(result.cable_ampacity_a, 18.0, 0.001, "2.5 mm2 B1 ampacity");
    expect(result.protection_ok, "installed 16 A protection satisfies basic Ib <= In <= Iz coordination");
    expect(result.suggested_breaker_a >= current, "breaker covers design current");
    expect(result.suggested_breaker_a <= result.cable_ampacity_a, "breaker protects cable");
    expect(result.voltage_drop_ok, "35 m run within voltage-drop limit");
    CircuitDesign underRated = design;
    underRated.protection.rated_current_a = 6.0;
    const CircuitDesignResult underRatedResult = CircuitSizer::evaluate(underRated);
    expect(!underRatedResult.protection_ok,
           "installed protection below design current is not marked coordinated");
    expect(underRatedResult.warnings.join(QStringLiteral(" ")).contains(QStringLiteral("Ib <= In")),
           "undersized protection emits the Ib <= In warning");

    CircuitDesign overRated = design;
    overRated.protection.rated_current_a = 25.0;
    const CircuitDesignResult overRatedResult = CircuitSizer::evaluate(overRated);
    expect(!overRatedResult.protection_ok,
           "installed protection above cable ampacity is not marked coordinated");
    expect(overRatedResult.warnings.join(QStringLiteral(" ")).contains(QStringLiteral("In <= Iz")),
           "oversized protection emits the In <= Iz warning");


    const CircuitDesignResult longResult = CircuitSizer::evaluate(motorDesign(200.0));
    expect(!longResult.voltage_drop_ok, "200 m run exceeds voltage-drop limit");
    expect(!longResult.warnings.isEmpty(), "long run emits warning");

    CircuitDesign hot = motorDesign(35.0);
    hot.cable.ambient_temperature_c = 45.0;
    hot.cable.grouped_circuits = 3;
    const CircuitDesignResult hotResult = CircuitSizer::evaluate(hot);
    expect(hotResult.suggested_cross_section_mm2 > result.suggested_cross_section_mm2 - 0.001,
           "derating never reduces the section");

    CircuitDesign invalid = motorDesign(35.0);
    invalid.load.power_w = 0.0;
    expect(!CircuitSizer::evaluate(invalid).warnings.isEmpty(), "invalid load is reported");

    CircuitDesign nonFinite = motorDesign(35.0);
    nonFinite.load.power_w = std::numeric_limits<double>::quiet_NaN();
    expect(CircuitSizer::designCurrent(nonFinite.load) == 0.0,
           "non-finite load power does not produce a current");
    expect(!CircuitSizer::evaluate(nonFinite).warnings.isEmpty(),
           "non-finite load power is reported");

    nonFinite = motorDesign(35.0);
    nonFinite.cable.length_m = std::numeric_limits<double>::infinity();
    expect(!CircuitSizer::evaluate(nonFinite).warnings.isEmpty(),
           "infinite cable length is reported");

    nonFinite = motorDesign(35.0);
    nonFinite.load.power_factor = 1.2;
    expect(CircuitSizer::designCurrent(nonFinite.load) == 0.0,
           "power factor above one is rejected by the calculator");

    nonFinite = motorDesign(35.0);
    nonFinite.cable.grouped_circuits = 7;
    expect(!CircuitSizer::evaluate(nonFinite).warnings.isEmpty(),
           "unsupported cable grouping is reported");

    if (failures == 0) {
        std::cout << "circuit design tests passed\n";
        return 0;
    }

    std::cerr << failures << " circuit design test(s) failed\n";
    return 1;
}
