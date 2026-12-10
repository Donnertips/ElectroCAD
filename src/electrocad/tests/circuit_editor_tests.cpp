/* SPDX-License-Identifier: GPL-2.0-or-later */
#include "circuitassignmenteditor.h"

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

static TerminalRef terminal(const char *component, const char *pin)
{
    TerminalRef reference;
    reference.component_id = component;
    reference.terminal_id = pin;
    return reference;
}

static CircuitAssignment assignment(const QString &id)
{
    CircuitAssignment value;
    value.circuit_id = id;
    value.protection_id = QStringLiteral("Q1");
    value.protection_terminal = terminal("PROT", "OUT");
    value.load_id = QStringLiteral("M1");
    value.load_terminal = terminal("MOTOR", "IN");
    value.load.power_w = 5500.0;
    value.load.power_factor = 0.85;
    value.load.efficiency = 0.90;
    value.load.supply = SupplySystem::ThreePhase400;
    value.cable.id = QStringLiteral("C-001");
    value.cable.length_m = 35.0;
    value.protection.id = QStringLiteral("Q1");
    value.protection.rated_current_a = 16.0;
    return value;
}

int main()
{
    ElectricalModel model;
    const TerminalRef protection = terminal("PROT", "OUT");
    const TerminalRef load = terminal("MOTOR", "IN");
    model.registerTerminal(protection);
    model.registerTerminal(load);
    model.connect(protection, load);

    ElectricalModel disconnected;
    disconnected.registerTerminal(protection);
    disconnected.registerTerminal(load);

    CircuitAssignmentEditor editor(&model);
    QString error;

    expect(!editor.canUndo() && !editor.canRedo(), "new editor has no history");
    expect(editor.add(assignment(QStringLiteral("CC-001")), &error), "valid assignment is added");
    expect(editor.assignments().size() == 1, "one assignment after add");
    expect(!editor.add(assignment(QStringLiteral("CC-001")), &error), "duplicate id is rejected");
    expect(!error.isEmpty(), "duplicate reports an error");

    CircuitAssignment changed = assignment(QStringLiteral("CC-001"));
    changed.load.power_w = 7500.0;
    expect(editor.update(changed, &error), "existing assignment is updated");
    expect(editor.find(QStringLiteral("CC-001"))->load.power_w == 7500.0, "update is stored");
    expect(!editor.update(assignment(QStringLiteral("CC-404")), &error), "unknown update is rejected");

    expect(editor.undo(), "update can be undone");
    expect(editor.find(QStringLiteral("CC-001"))->load.power_w == 5500.0, "undo restores power");
    expect(editor.canRedo(), "redo is available after undo");
    expect(editor.redo(), "update can be redone");
    expect(editor.find(QStringLiteral("CC-001"))->load.power_w == 7500.0, "redo reapplies power");

    expect(editor.remove(QStringLiteral("CC-001"), &error), "assignment is removed");
    expect(editor.assignments().isEmpty(), "list empty after remove");
    expect(editor.undo(), "remove can be undone");
    expect(editor.assignments().size() == 1, "undo restores removed assignment");

    expect(editor.add(assignment(QStringLiteral("CC-002")), &error), "second assignment is added");
    expect(editor.undo(), "add can be undone");
    expect(editor.canRedo(), "redo exists after undo");
    expect(editor.add(assignment(QStringLiteral("CC-003")), &error), "new edit after undo");
    expect(!editor.canRedo(), "new edit clears redo history");

    const double invalidNumbers[] = {
        std::numeric_limits<double>::quiet_NaN(),
        std::numeric_limits<double>::infinity(),
        -std::numeric_limits<double>::infinity()
    };
    for (double invalidNumber : invalidNumbers) {
        CircuitAssignment malformed = assignment(QStringLiteral("CC-NAN"));
        malformed.load.power_w = invalidNumber;
        expect(!editor.add(malformed, &error), "non-finite load power is rejected");

        malformed = assignment(QStringLiteral("CC-PF"));
        malformed.load.power_factor = invalidNumber;
        expect(!editor.add(malformed, &error), "non-finite power factor is rejected");

        malformed = assignment(QStringLiteral("CC-CABLE"));
        malformed.cable.length_m = invalidNumber;
        expect(!editor.add(malformed, &error), "non-finite cable length is rejected");

        malformed = assignment(QStringLiteral("CC-PROTECTION"));
        malformed.protection.rated_current_a = invalidNumber;
        expect(!editor.add(malformed, &error), "non-finite protection current is rejected");
    }

    CircuitAssignment invalidPowerFactor = assignment(QStringLiteral("CC-PF-RANGE"));
    invalidPowerFactor.load.power_factor = 1.2;
    expect(!editor.add(invalidPowerFactor, &error), "power factor above one is rejected");

    CircuitAssignment invalidEfficiency = assignment(QStringLiteral("CC-EFFICIENCY"));
    invalidEfficiency.load.efficiency = 0.0;
    expect(!editor.add(invalidEfficiency, &error), "zero efficiency is rejected");

    CircuitAssignment invalidGrouping = assignment(QStringLiteral("CC-GROUPING"));
    invalidGrouping.cable.grouped_circuits = 7;
    expect(!editor.add(invalidGrouping, &error), "unsupported grouping is rejected");

    CircuitAssignment invalid = assignment(QStringLiteral("CC-009"));
    invalid.load.power_w = 0.0;
    const int before = editor.assignments().size();
    expect(!editor.add(invalid, &error), "invalid assignment is rejected");
    expect(editor.assignments().size() == before, "rejected add leaves state unchanged");

    editor.setModel(&disconnected);
    expect(!editor.add(assignment(QStringLiteral("CC-010")), &error), "unconnected terminals are rejected");
    editor.setModel(nullptr);
    expect(!editor.add(assignment(QStringLiteral("CC-011")), &error), "missing model is rejected");

    editor.setAssignments(QVector<CircuitAssignment>());
    expect(!editor.canUndo() && !editor.canRedo(), "setAssignments clears history");

    if (failures == 0) {
        std::cout << "circuit assignment editor tests passed\n";
        return 0;
    }

    std::cerr << failures << " circuit assignment editor test(s) failed\n";
    return 1;
}
