/* SPDX-License-Identifier: GPL-2.0-or-later */
#include <QtTest>
#include <QUndoStack>

#include "circuitassignmentcommand.h"

using namespace electrocad;

namespace {

TerminalRef terminal(const char *component, const char *pin)
{
    TerminalRef reference;
    reference.component_id = component;
    reference.terminal_id = pin;
    return reference;
}

CircuitAssignment assignment(const QString &id)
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

} // namespace

class TestCircuitUndo : public QObject
{
    Q_OBJECT

private slots:
    void init();
    void addCanBeUndoneAndRedone();
    void updateCanBeUndoneAndRedone();
    void removeCanBeUndoneAndRedone();
    void rejectedEditsAreNotPushed();
    void mixedHistoryStaysConsistent();

private:
    ElectricalModel m_model;
};

void TestCircuitUndo::init()
{
    m_model = ElectricalModel();
    const TerminalRef protection = terminal("PROT", "OUT");
    const TerminalRef load = terminal("MOTOR", "IN");
    m_model.registerTerminal(protection);
    m_model.registerTerminal(load);
    m_model.connect(protection, load);
}

void TestCircuitUndo::addCanBeUndoneAndRedone()
{
    CircuitAssignmentEditor editor(&m_model);
    QUndoStack stack;

    QVERIFY(pushAddCircuit(stack, editor, assignment(QStringLiteral("CC-001"))));
    QCOMPARE(stack.count(), 1);
    QCOMPARE(editor.assignments().size(), 1);

    stack.undo();
    QCOMPARE(editor.assignments().size(), 0);

    stack.redo();
    QCOMPARE(editor.assignments().size(), 1);
    QVERIFY(editor.find(QStringLiteral("CC-001")) != nullptr);
}

void TestCircuitUndo::updateCanBeUndoneAndRedone()
{
    CircuitAssignmentEditor editor(&m_model);
    QUndoStack stack;
    QVERIFY(pushAddCircuit(stack, editor, assignment(QStringLiteral("CC-001"))));

    CircuitAssignment changed = assignment(QStringLiteral("CC-001"));
    changed.load.power_w = 7500.0;
    QVERIFY(pushUpdateCircuit(stack, editor, changed));
    QCOMPARE(editor.find(QStringLiteral("CC-001"))->load.power_w, 7500.0);

    stack.undo();
    QCOMPARE(editor.find(QStringLiteral("CC-001"))->load.power_w, 5500.0);

    stack.redo();
    QCOMPARE(editor.find(QStringLiteral("CC-001"))->load.power_w, 7500.0);
}

void TestCircuitUndo::removeCanBeUndoneAndRedone()
{
    CircuitAssignmentEditor editor(&m_model);
    QUndoStack stack;
    QVERIFY(pushAddCircuit(stack, editor, assignment(QStringLiteral("CC-001"))));
    QVERIFY(pushRemoveCircuit(stack, editor, QStringLiteral("CC-001")));
    QCOMPARE(editor.assignments().size(), 0);

    stack.undo();
    QCOMPARE(editor.assignments().size(), 1);

    stack.redo();
    QCOMPARE(editor.assignments().size(), 0);
}

void TestCircuitUndo::rejectedEditsAreNotPushed()
{
    CircuitAssignmentEditor editor(&m_model);
    QUndoStack stack;
    QString error;

    CircuitAssignment invalid = assignment(QStringLiteral("CC-009"));
    invalid.load.power_w = 0.0;
    QVERIFY(!pushAddCircuit(stack, editor, invalid, &error));
    QVERIFY(!error.isEmpty());
    QVERIFY(!pushUpdateCircuit(stack, editor, assignment(QStringLiteral("CC-404")), &error));
    QVERIFY(!pushRemoveCircuit(stack, editor, QStringLiteral("CC-404"), &error));
    QCOMPARE(stack.count(), 0);
    QCOMPARE(editor.assignments().size(), 0);
}

void TestCircuitUndo::mixedHistoryStaysConsistent()
{
    CircuitAssignmentEditor editor(&m_model);
    QUndoStack stack;

    QVERIFY(pushAddCircuit(stack, editor, assignment(QStringLiteral("CC-001"))));
    QVERIFY(pushAddCircuit(stack, editor, assignment(QStringLiteral("CC-002"))));
    QVERIFY(pushRemoveCircuit(stack, editor, QStringLiteral("CC-001")));
    QCOMPARE(editor.assignments().size(), 1);

    stack.undo();
    stack.undo();
    QCOMPARE(editor.assignments().size(), 1);
    QVERIFY(editor.find(QStringLiteral("CC-001")) != nullptr);

    stack.redo();
    stack.redo();
    QCOMPARE(editor.assignments().size(), 1);
    QVERIFY(editor.find(QStringLiteral("CC-002")) != nullptr);

    stack.undo();
    QVERIFY(pushAddCircuit(stack, editor, assignment(QStringLiteral("CC-003"))));
    QVERIFY(!stack.canRedo());
    QCOMPARE(editor.assignments().size(), 2);
}

QTEST_APPLESS_MAIN(TestCircuitUndo)
#include "circuit_undo_tests.moc"
