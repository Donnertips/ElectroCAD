/* SPDX-License-Identifier: GPL-2.0-or-later */
#pragma once

#include <QString>
#include <QStringList>
#include <QVector>

namespace electrocad {

enum class SupplySystem {
    SinglePhase230,
    ThreePhase400
};

enum class InstallationMethod {
    B1,
    B2,
    C
};

struct ElectricalLoad {
    QString id;
    QString description;
    double power_w = 0.0;
    double power_factor = 1.0;
    double efficiency = 1.0;
    SupplySystem supply = SupplySystem::SinglePhase230;
    bool is_motor = false;
    double starting_factor = 1.0;
    // Explicitly identifies a neutral conductor on three-phase circuits.
    // Single-phase circuits are modelled as L + N + PE by default.
    bool neutral_required = false;
};

struct ProtectiveDevice {
    QString id;
    QString description;
    double rated_current_a = 0.0;
    double breaking_capacity_ka = 0.0;
    QString curve;
};

struct CableRun {
    QString id;
    QString from_id;
    QString to_id;
    double length_m = 0.0;
    double cross_section_mm2 = 0.0;
    double min_cross_section_mm2 = 2.5;
    InstallationMethod method = InstallationMethod::B1;
    double ambient_temperature_c = 30.0;
    int grouped_circuits = 1;
};

struct CircuitDesign {
    ElectricalLoad load;
    CableRun cable;
    ProtectiveDevice protection;
};

struct CircuitDesignResult {
    double design_current_a = 0.0;
    double motor_starting_current_a = 0.0;
    double cable_ampacity_a = 0.0;
    double suggested_breaker_a = 0.0; // Theoretical standard rating; not the installed device.
    double suggested_cross_section_mm2 = 0.0;
    double voltage_drop_v = 0.0;
    double voltage_drop_percent = 0.0;
    bool protection_ok = false; // Basic Ib <= In <= Iz only; not full protective-device verification.
    bool voltage_drop_ok = false;
    QStringList warnings;
};

class CircuitSizer final {
public:
    static double designCurrent(const ElectricalLoad &load);
    static double motorStartingCurrent(const ElectricalLoad &load);
    static double cableAmpacity(const CableRun &cable);
    static double voltageDropVolts(const ElectricalLoad &load,
                                   const CableRun &cable,
                                   double current_a);
    static QVector<double> standardBreakerRatings();
    static QVector<double> standardCrossSections();
    static CircuitDesignResult evaluate(const CircuitDesign &design);
};

} // namespace electrocad
