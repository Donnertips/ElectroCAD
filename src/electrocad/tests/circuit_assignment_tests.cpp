/* SPDX-License-Identifier: GPL-2.0-or-later */
#include "circuitassignment.h"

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

static TerminalRef terminal(const char *component, const char *pin)
{
    TerminalRef reference;
    reference.component_id = component;
    reference.terminal_id = pin;
    return reference;
}

static CircuitAssignment assignment()
{
    CircuitAssignment assignment;
    assignment.circuit_id = QStringLiteral("CC-001");
    assignment.protection_id = QStringLiteral("Q1");
    assignment.protection_terminal = terminal("PROT", "OUT");
    assignment.load_id = QStringLiteral("M1");
    assignment.load_description = QStringLiteral("Motor de 5,5 kW");
    assignment.load_terminal = terminal("MOTOR", "IN");

    assignment.load.power_w = 5500.0;
    assignment.load.power_factor = 0.85;
    assignment.load.efficiency = 0.90;
    assignment.load.supply = SupplySystem::ThreePhase400;
    assignment.load.is_motor = true;
    assignment.load.starting_factor = 6.0;

    assignment.cable.id = QStringLiteral("C-001");
    assignment.cable.length_m = 35.0;
    assignment.cable.method = InstallationMethod::B1;

    assignment.protection.id = QStringLiteral("Q1");
    assignment.protection.description = QStringLiteral("Disjuntor motor");
    assignment.protection.rated_current_a = 16.0;

    return assignment;
}

int main()
{
    ElectricalModel model;
    const TerminalRef protection = terminal("PROT", "OUT");
    const TerminalRef load = terminal("MOTOR", "IN");
    model.registerTerminal(protection);
    model.registerTerminal(load);
    model.connect(protection, load);

    bool ok = false;
    QString error;
    const CircuitDesign design = TopologyCircuitMapper::createDesign(
        model, assignment(), &ok, &error);

    expect(ok, "direct connection creates a design");
    expect(error.isEmpty(), "direct connection has no error");
    expect(design.load.id == QStringLiteral("M1"), "load id is preserved");
    expect(design.cable.from_id == QStringLiteral("Q1"), "cable origin is protection");
    expect(design.cable.to_id == QStringLiteral("M1"), "cable destination is load");

    const CircuitDesignResult result = CircuitSizer::evaluate(design);
    expect(result.suggested_cross_section_mm2 >= 2.5, "mapped circuit is sized");

    ElectricalModel netModel;
    netModel.registerTerminal(protection);
    netModel.registerTerminal(load);
    netModel.createNet("NET-1");
    netModel.assignTerminalToNet(protection, "NET-1");
    netModel.assignTerminalToNet(load, "NET-1");

    ok = false;
    error.clear();
    const CircuitDesign netDesign = TopologyCircuitMapper::createDesign(
        netModel, assignment(), &ok, &error);
    expect(ok, "same-net terminals create a design");
    expect(netDesign.load.id == QStringLiteral("M1"), "same-net design has load");

    ElectricalModel disconnected;
    disconnected.registerTerminal(protection);
    disconnected.registerTerminal(load);

    ok = true;
    error.clear();
    TopologyCircuitMapper::createDesign(disconnected, assignment(), &ok, &error);
    expect(!ok, "unconnected terminals are rejected");
    expect(!error.isEmpty(), "unconnected terminals report an error");


    // Continuity must also be recognized through intermediate terminals
    // and multiple conductor segments, not only one direct conductor.
    ElectricalModel branchedPath;
    const TerminalRef pathStart = terminal("QF2", "2");
    const TerminalRef junctionA = terminal("X1", "1");
    const TerminalRef junctionB = terminal("X1", "2");
    const TerminalRef pathEnd = terminal("M2", "U");
    const TerminalRef isolated = terminal("X9", "1");
    for (const TerminalRef &reference : {pathStart, junctionA, junctionB, pathEnd, isolated}) {
        expect(branchedPath.registerTerminal(reference), "register continuity path terminal");
    }
    expect(branchedPath.connect(pathStart, junctionA) == ConnectionError::None,
           "connect first continuity segment");
    expect(branchedPath.connect(junctionA, junctionB) == ConnectionError::None,
           "connect intermediate terminal bridge");
    expect(branchedPath.connect(junctionB, pathEnd) == ConnectionError::None,
           "connect final continuity segment");
    error.clear();
    expect(TopologyCircuitMapper::terminalsConnected(branchedPath, pathStart, pathEnd, &error),
           "multi-segment path is electrically continuous");
    expect(error.isEmpty(), "multi-segment continuity has no error");
    error.clear();
    expect(!TopologyCircuitMapper::terminalsConnected(branchedPath, pathStart, isolated, &error),
           "isolated terminal remains electrically disconnected");
    expect(!error.isEmpty(), "disconnected path reports an error");

    CircuitAssignment invalid = assignment();
    invalid.load.power_w = 0.0;
    expect(!TopologyCircuitMapper::validate(invalid).isEmpty(),
           "invalid assignment is reported");

    if (failures == 0) {
        std::cout << "circuit assignment tests passed\n";
        return 0;
    }

    std::cerr << failures << " circuit assignment test(s) failed\n";
    return 1;
}
