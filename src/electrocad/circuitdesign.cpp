/* SPDX-License-Identifier: GPL-2.0-or-later */
#include "circuitdesign.h"

#include <QtGlobal>
#include <QtMath>

#include <cmath>

namespace electrocad {

namespace {

constexpr double kCopperConductivity = 56.0;
constexpr double kMaximumVoltageDropPercent = 5.0;

// Initial baseline for copper/PVC 70 C conductors at 30 C with three loaded
// conductors, following the IEC 60364-5-52 method tables. Values must be
// verified against the standard and manufacturer data before production use.
double baseAmpacity(double cross_section_mm2, InstallationMethod method)
{
    static const QVector<double> sections = {
        1.5, 2.5, 4.0, 6.0, 10.0, 16.0, 25.0, 35.0, 50.0
    };
    static const QVector<double> b1 = {13.5, 18.0, 24.0, 31.0, 42.0, 56.0, 73.0, 89.0, 110.0};
    static const QVector<double> b2 = {15.5, 21.0, 28.0, 36.0, 50.0, 68.0, 89.0, 110.0, 134.0};
    static const QVector<double> c = {17.5, 24.0, 32.0, 41.0, 57.0, 76.0, 96.0, 119.0, 144.0};

    const int index = sections.indexOf(cross_section_mm2);
    if (index < 0) {
        return 0.0;
    }

    switch (method) {
    case InstallationMethod::B1:
        return b1.at(index);
    case InstallationMethod::B2:
        return b2.at(index);
    case InstallationMethod::C:
        return c.at(index);
    }

    return 0.0;
}

double ambientCorrection(double temperature_c)
{
    if (temperature_c <= 30.0) {
        return 1.0;
    }
    if (temperature_c <= 35.0) {
        return 0.94;
    }
    if (temperature_c <= 40.0) {
        return 0.87;
    }
    if (temperature_c <= 45.0) {
        return 0.79;
    }
    if (temperature_c <= 50.0) {
        return 0.71;
    }
    return 0.0;
}

double groupingCorrection(int grouped_circuits)
{
    switch (grouped_circuits) {
    case 1:
        return 1.0;
    case 2:
        return 0.80;
    case 3:
        return 0.70;
    case 4:
        return 0.65;
    case 5:
        return 0.60;
    case 6:
        return 0.57;
    default:
        return 0.0;
    }
}

} // namespace

double CircuitSizer::designCurrent(const ElectricalLoad &load)
{
    if (!std::isfinite(load.power_w) || !std::isfinite(load.power_factor)
        || !std::isfinite(load.efficiency) || load.power_w <= 0.0
        || load.power_factor <= 0.0 || load.power_factor > 1.0
        || load.efficiency <= 0.0 || load.efficiency > 1.0) {
        return 0.0;
    }

    const double apparent = load.power_w / (load.power_factor * load.efficiency);

    if (load.supply == SupplySystem::ThreePhase400) {
        return apparent / (qSqrt(3.0) * 400.0);
    }

    return apparent / 230.0;
}

double CircuitSizer::motorStartingCurrent(const ElectricalLoad &load)
{
    if (!load.is_motor || !std::isfinite(load.starting_factor)
        || load.starting_factor < 1.0) {
        return 0.0;
    }

    return designCurrent(load) * load.starting_factor;
}

double CircuitSizer::cableAmpacity(const CableRun &cable)
{
    if (!std::isfinite(cable.cross_section_mm2)
        || !std::isfinite(cable.ambient_temperature_c)
        || cable.cross_section_mm2 <= 0.0) {
        return 0.0;
    }

    const double ambient = ambientCorrection(cable.ambient_temperature_c);
    const double grouping = groupingCorrection(cable.grouped_circuits);

    if (ambient <= 0.0 || grouping <= 0.0) {
        return 0.0;
    }

    return baseAmpacity(cable.cross_section_mm2, cable.method) * ambient * grouping;
}

double CircuitSizer::voltageDropVolts(const ElectricalLoad &load,
                                      const CableRun &cable,
                                      double current_a)
{
    if (!std::isfinite(cable.cross_section_mm2) || !std::isfinite(cable.length_m)
        || !std::isfinite(current_a) || cable.cross_section_mm2 <= 0.0
        || cable.length_m <= 0.0 || current_a < 0.0) {
        return 0.0;
    }

    const double resistance_per_km = 1000.0 / (kCopperConductivity * cable.cross_section_mm2);
    const double length_km = cable.length_m / 1000.0;

    if (load.supply == SupplySystem::ThreePhase400) {
        return qSqrt(3.0) * resistance_per_km * length_km * current_a;
    }

    return 2.0 * resistance_per_km * length_km * current_a;
}

QVector<double> CircuitSizer::standardBreakerRatings()
{
    return {
        6.0, 10.0, 13.0, 16.0, 20.0, 25.0, 32.0, 40.0,
        50.0, 63.0, 80.0, 100.0, 125.0, 160.0, 200.0, 250.0
    };
}

QVector<double> CircuitSizer::standardCrossSections()
{
    return {1.5, 2.5, 4.0, 6.0, 10.0, 16.0, 25.0, 35.0, 50.0};
}

CircuitDesignResult CircuitSizer::evaluate(const CircuitDesign &design)
{
    CircuitDesignResult result;
    result.design_current_a = designCurrent(design.load);
    result.motor_starting_current_a = motorStartingCurrent(design.load);

    const double numericValues[] = {
        design.load.power_w, design.load.power_factor, design.load.efficiency,
        design.load.starting_factor, design.cable.length_m,
        design.cable.cross_section_mm2, design.cable.min_cross_section_mm2,
        design.cable.ambient_temperature_c,
        design.protection.rated_current_a,
        design.protection.breaking_capacity_ka
    };
    for (double value : numericValues) {
        if (!std::isfinite(value)) {
            result.warnings << QStringLiteral("Os parâmetros do circuito têm de ser valores numéricos finitos.");
            return result;
        }
    }

    if (result.design_current_a <= 0.0
        || design.cable.length_m <= 0.0
        || design.cable.min_cross_section_mm2 <= 0.0
        || design.cable.grouped_circuits < 1
        || design.cable.grouped_circuits > 6) {
        result.warnings << QStringLiteral("A carga, o cabo ou as condições de instalação têm parâmetros inválidos.");
        return result;
    }

    if (design.protection.rated_current_a <= 0.0) {
        result.warnings << QStringLiteral("A corrente nominal da proteção instalada tem de ser positiva.");
        return result;
    }

    CableRun selected = design.cable;
    bool found = false;
    for (const double section : standardCrossSections()) {
        if (section < design.cable.min_cross_section_mm2) {
            continue;
        }
        CableRun candidate = design.cable;
        candidate.cross_section_mm2 = section;
        const double ampacity = cableAmpacity(candidate);
        if (ampacity >= result.design_current_a) {
            selected = candidate;
            result.cable_ampacity_a = ampacity;
            found = true;
            break;
        }
    }

    if (!found) {
        result.warnings << QStringLiteral("Nenhuma secção padrão suporta a corrente de projeto nas condições indicadas.");
        return result;
    }

    result.suggested_cross_section_mm2 = selected.cross_section_mm2;

    for (const double rating : standardBreakerRatings()) {
        if (rating >= result.design_current_a && rating <= result.cable_ampacity_a) {
            result.suggested_breaker_a = rating;
            break;
        }
    }

    if (result.suggested_breaker_a <= 0.0) {
        result.warnings << QStringLiteral("Não foi encontrada uma corrente nominal padrão que satisfaça a corrente de projeto e a ampacidade do cabo.");
    }

    // Check the installed protective device, not merely whether some standard
    // rating could theoretically be selected. This is the basic Ib <= In <= Iz
    // current-coordination check; it is not a short-circuit or disconnection-time
    // verification.
    if (design.protection.rated_current_a < result.design_current_a) {
        result.warnings << QStringLiteral("A corrente nominal da proteção instalada é inferior à corrente de projeto (Ib <= In não cumprido).");
    } else if (design.protection.rated_current_a > result.cable_ampacity_a) {
        result.warnings << QStringLiteral("A corrente nominal da proteção instalada excede a ampacidade do cabo (In <= Iz não cumprido).");
    } else {
        result.protection_ok = true;
    }

    if (design.protection.breaking_capacity_ka <= 0.0) {
        result.warnings << QStringLiteral("O poder de corte da proteção não está indicado.");
    }

    result.warnings << QStringLiteral("Verificação limitada: corrente de curto-circuito, poder de corte efetivo, curva de disparo e tempos de desligamento não foram verificados.");

    result.voltage_drop_v = voltageDropVolts(design.load, selected, result.design_current_a);
    const double supply_voltage = design.load.supply == SupplySystem::ThreePhase400 ? 400.0 : 230.0;
    result.voltage_drop_percent = (result.voltage_drop_v / supply_voltage) * 100.0;
    result.voltage_drop_ok = result.voltage_drop_percent <= kMaximumVoltageDropPercent;

    if (!result.voltage_drop_ok) {
        result.warnings << QStringLiteral("A queda de tensão excede 5 %. Aumente a secção ou reduza o comprimento.");
    }

    if (design.load.is_motor && result.motor_starting_current_a > 0.0) {
        result.warnings << QStringLiteral("Validar a curva do disjuntor face à corrente de arranque de %1 A.")
            .arg(result.motor_starting_current_a, 0, 'f', 1);
    }

    return result;
}

} // namespace electrocad
