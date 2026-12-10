/* SPDX-License-Identifier: GPL-2.0-or-later */
#include "circuitassignmentcommandbridge.h"

#include <QUndoCommand>
#include <QUndoStack>
#include <utility>

namespace electrocad {
namespace {

class AssignmentSnapshotCommand final : public QUndoCommand {
public:
    AssignmentSnapshotCommand(CircuitAssignmentEditor &editor,
                              QVector<CircuitAssignment> before,
                              QVector<CircuitAssignment> after,
                              const QString &text)
        : m_editor(&editor), m_before(std::move(before)), m_after(std::move(after))
    {
        setText(text);
    }

    void undo() override
    {
        if (m_editor) {
            m_editor->setAssignments(m_before);
        }
    }

    void redo() override
    {
        if (m_editor) {
            m_editor->setAssignments(m_after);
        }
    }

private:
    CircuitAssignmentEditor *m_editor;
    QVector<CircuitAssignment> m_before;
    QVector<CircuitAssignment> m_after;
};

} // namespace

CircuitAssignmentCommandBridge::CircuitAssignmentCommandBridge(
    CircuitAssignmentEditor &editor, QUndoStack &documentUndoStack)
    : m_editor(&editor), m_undoStack(&documentUndoStack)
{
}

bool CircuitAssignmentCommandBridge::pushValidatedSnapshot(
    const QVector<CircuitAssignment> &next, const QString &commandText)
{
    if (!m_editor || !m_undoStack) {
        return false;
    }

    m_undoStack->push(new AssignmentSnapshotCommand(
        *m_editor, m_editor->assignments(), next, commandText));
    return true;
}

bool CircuitAssignmentCommandBridge::add(const CircuitAssignment &assignment,
                                         QString *error)
{
    if (!m_editor || !m_undoStack) {
        if (error) {
            *error = QStringLiteral("O editor ou o histórico do documento não está disponível.");
        }
        return false;
    }

    CircuitAssignmentEditor candidate = *m_editor;
    if (!candidate.add(assignment, error)) {
        return false;
    }
    return pushValidatedSnapshot(candidate.assignments(),
                                 QStringLiteral("Adicionar circuito"));
}

bool CircuitAssignmentCommandBridge::update(const CircuitAssignment &assignment,
                                            QString *error)
{
    if (!m_editor || !m_undoStack) {
        if (error) {
            *error = QStringLiteral("O editor ou o histórico do documento não está disponível.");
        }
        return false;
    }

    CircuitAssignmentEditor candidate = *m_editor;
    if (!candidate.update(assignment, error)) {
        return false;
    }
    return pushValidatedSnapshot(candidate.assignments(),
                                 QStringLiteral("Editar circuito"));
}

bool CircuitAssignmentCommandBridge::remove(const QString &circuitId, QString *error)
{
    if (!m_editor || !m_undoStack) {
        if (error) {
            *error = QStringLiteral("O editor ou o histórico do documento não está disponível.");
        }
        return false;
    }

    CircuitAssignmentEditor candidate = *m_editor;
    if (!candidate.remove(circuitId, error)) {
        return false;
    }
    return pushValidatedSnapshot(candidate.assignments(),
                                 QStringLiteral("Remover circuito"));
}

} // namespace electrocad
