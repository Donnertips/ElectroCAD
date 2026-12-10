/* SPDX-License-Identifier: GPL-2.0-or-later */
#include "circuitassignmentcommand.h"

#include <QUndoStack>

namespace electrocad {

CircuitAssignmentCommand::CircuitAssignmentCommand(CircuitAssignmentEditor &editor,
                                                   Kind kind,
                                                   const CircuitAssignment &assignment) :
    m_editor(&editor),
    m_kind(kind),
    m_assignment(assignment)
{
    switch (kind) {
    case Kind::Add:
        setText(QStringLiteral("Adicionar circuito %1").arg(assignment.circuit_id));
        break;
    case Kind::Update:
        setText(QStringLiteral("Alterar circuito %1").arg(assignment.circuit_id));
        break;
    case Kind::Remove:
        setText(QStringLiteral("Remover circuito %1").arg(assignment.circuit_id));
        break;
    }
}

bool CircuitAssignmentCommand::apply(QString *error)
{
    switch (m_kind) {
    case Kind::Add:
        return m_editor->add(m_assignment, error);
    case Kind::Update:
        return m_editor->update(m_assignment, error);
    case Kind::Remove:
        return m_editor->remove(m_assignment.circuit_id, error);
    }
    return false;
}

void CircuitAssignmentCommand::undo()
{
    m_editor->undo();
}

void CircuitAssignmentCommand::redo()
{
    // QUndoStack::push() calls redo() immediately. The helpers have already
    // applied the edit to validate it, so the first redo() must not repeat it.
    if (m_already_applied) {
        m_already_applied = false;
        return;
    }
    apply(nullptr);
}

bool pushAddCircuit(QUndoStack &stack,
                    CircuitAssignmentEditor &editor,
                    const CircuitAssignment &assignment,
                    QString *error)
{
    auto *command = new CircuitAssignmentCommand(
        editor, CircuitAssignmentCommand::Kind::Add, assignment);
    if (!command->apply(error)) {
        delete command;
        return false;
    }
    command->m_already_applied = true;
    stack.push(command);
    return true;
}

bool pushUpdateCircuit(QUndoStack &stack,
                       CircuitAssignmentEditor &editor,
                       const CircuitAssignment &assignment,
                       QString *error)
{
    auto *command = new CircuitAssignmentCommand(
        editor, CircuitAssignmentCommand::Kind::Update, assignment);
    if (!command->apply(error)) {
        delete command;
        return false;
    }
    command->m_already_applied = true;
    stack.push(command);
    return true;
}

bool pushRemoveCircuit(QUndoStack &stack,
                       CircuitAssignmentEditor &editor,
                       const QString &circuitId,
                       QString *error)
{
    CircuitAssignment assignment;
    assignment.circuit_id = circuitId;
    auto *command = new CircuitAssignmentCommand(
        editor, CircuitAssignmentCommand::Kind::Remove, assignment);
    if (!command->apply(error)) {
        delete command;
        return false;
    }
    command->m_already_applied = true;
    stack.push(command);
    return true;
}

} // namespace electrocad
