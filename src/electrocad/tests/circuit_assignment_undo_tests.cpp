/* SPDX-License-Identifier: GPL-2.0-or-later */
#include "circuitassignmentcommandbridge.h"

#include <QUndoStack>
#include <iostream>
#include <memory>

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

    CircuitAssignmentEditor editor(&model);
    QUndoStack documentUndoStack;
    CircuitAssignmentCommandBridge bridge(editor, documentUndoStack);
    QString error;

    expect(bridge.add(assignment(QStringLiteral("CC-001")), &error),
           "valid circuit assignment is added through document history");
    expect(editor.assignments().size() == 1, "add updates editor state");
    expect(documentUndoStack.canUndo(), "add is recorded in document undo stack");
    expect(!editor.canUndo() && !editor.canRedo(),
           "integrated editor does not maintain a second active history");

    documentUndoStack.undo();
    expect(editor.assignments().isEmpty(), "document undo removes added circuit");
    documentUndoStack.redo();
    expect(editor.assignments().size() == 1, "document redo restores added circuit");

    CircuitAssignment changed = assignment(QStringLiteral("CC-001"));
    changed.load.power_w = 7500.0;
    expect(bridge.update(changed, &error), "update is recorded");
    expect(editor.find(QStringLiteral("CC-001"))->load.power_w == 7500.0,
           "updated value is applied");
    documentUndoStack.undo();
    expect(editor.find(QStringLiteral("CC-001"))->load.power_w == 5500.0,
           "undo restores previous circuit values");
    documentUndoStack.redo();
    expect(editor.find(QStringLiteral("CC-001"))->load.power_w == 7500.0,
           "redo reapplies circuit values");

    expect(bridge.remove(QStringLiteral("CC-001"), &error), "remove is recorded");
    expect(editor.assignments().isEmpty(), "remove updates editor state");
    documentUndoStack.undo();
    expect(editor.assignments().size() == 1, "undo restores removed circuit");

    const int historyBeforeInvalid = documentUndoStack.count();
    CircuitAssignment invalid = assignment(QStringLiteral("CC-INVALID"));
    invalid.load.power_factor = 1.5;
    expect(!bridge.add(invalid, &error), "invalid assignment is rejected");
    expect(documentUndoStack.count() == historyBeforeInvalid,
           "rejected edit does not pollute document undo history");

    QUndoStack survivingDocumentHistory;
    auto transientEditor = std::make_unique<CircuitAssignmentEditor>(&model);
    auto transientBridge = std::make_unique<CircuitAssignmentCommandBridge>(
        *transientEditor, survivingDocumentHistory);
    expect(transientBridge->add(assignment(QStringLiteral("CC-LIFETIME")), &error),
           "transient editor accepts an assignment");
    transientEditor.reset();
    expect(!transientBridge->add(assignment(QStringLiteral("CC-AFTER-CLOSE")), &error),
           "bridge refuses edits after its editor has been destroyed");
    survivingDocumentHistory.undo();
    survivingDocumentHistory.redo();
    expect(true, "document undo history safely ignores commands after editor destruction");

    // Initial persistence failures reject a new command. Failures during undo/redo
    // must not desynchronize the native QUndoStack from the in-memory editor.
    ElectricalModel failureModel;
    failureModel.registerTerminal(protection);
    failureModel.registerTerminal(load);
    failureModel.connect(protection, load);
    CircuitAssignmentEditor failureEditor(&failureModel);
    QUndoStack failureHistory;
    bool allowPersistence = true;
    CircuitAssignmentCommandBridge failureBridge(
        failureEditor, failureHistory,
        [&allowPersistence](const QVector<CircuitAssignment> &) { return allowPersistence; });
    allowPersistence = false;
    error.clear();
    const int historyBeforePersistenceFailure = failureHistory.count();
    expect(!failureBridge.add(assignment(QStringLiteral("CC-PERSIST-FAIL")), &error),
           "assignment is rejected when initial persistence fails");
    expect(!error.trimmed().isEmpty(),
           "initial persistence failure provides a useful error message");
    expect(failureEditor.assignments().isEmpty(),
           "initial persistence failure leaves editor unchanged");
    expect(failureHistory.count() == historyBeforePersistenceFailure,
           "initial persistence failure does not add an undo command");

    allowPersistence = true;
    error.clear();
    expect(failureBridge.add(assignment(QStringLiteral("CC-PERSIST")), &error),
           "assignment with persistence callback is added");
    allowPersistence = false;
    failureHistory.undo();
    expect(failureEditor.assignments().isEmpty(),
           "failed undo persistence still applies the undo snapshot");
    expect(failureHistory.index() == 0,
           "failed undo persistence keeps native history index aligned with editor state");
    expect(failureBridge.hasPendingPersistence(),
           "failed undo persistence records a recoverable pending snapshot");
    failureHistory.redo();
    expect(failureEditor.assignments().size() == 1,
           "failed redo persistence still applies the redo snapshot");
    expect(failureHistory.index() == 1,
           "failed redo persistence keeps native history index aligned with editor state");
    expect(failureBridge.hasPendingPersistence(),
           "failed redo persistence remains marked as pending");
    allowPersistence = true;
    expect(failureBridge.retryPendingPersistence(&error),
           "pending snapshot can be persisted after storage recovers");
    expect(!failureBridge.hasPendingPersistence(),
           "successful retry clears pending persistence state");
    failureHistory.undo();
    expect(failureEditor.assignments().isEmpty(),
           "undo remains available after persistence recovery");

    if (failures == 0) {
        std::cout << "circuit assignment native undo tests passed\n";
        return 0;
    }

    std::cerr << failures << " circuit assignment native undo test(s) failed\n";
    return 1;
}
