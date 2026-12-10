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
                              std::weak_ptr<int> editorLifetime,
                              QVector<CircuitAssignment> before,
                              QVector<CircuitAssignment> after,
                              const QString &text)
        : m_editor(&editor),
          m_editorLifetime(std::move(editorLifetime)),
          m_before(std::move(before)),
          m_after(std::move(after))
    {
        setText(text);
    }

    void undo() override
    {
        if (!m_editorLifetime.expired()) {
            m_editor->setAssignments(m_before);
        }
    }

    void redo() override
    {
        if (!m_editorLifetime.expired()) {
            m_editor->setAssignments(m_after);
        }
    }

private:
    CircuitAssignmentEditor *m_editor;
    std::weak_ptr<int> m_editorLifetime;
    QVector<CircuitAssignment> m_before;
    QVector<CircuitAssignment> m_after;
};

} // namespace

CircuitAssignmentCommandBridge::CircuitAssignmentCommandBridge(
    CircuitAssignmentEditor &editor, QUndoStack &documentUndoStack)
    : m_editor(&editor),
      m_editorLifetime(editor.lifetimeToken()),
      m_undoStack(&documentUndoStack)
{
}

bool CircuitAssignmentCommandBridge::isAvailable(QString *error) const
{
    if (!m_editor || m_editorLifetime.expired() || m_undoStack.isNull()) {
        if (error) {
            *error = QStringLiteral("O editor ou o histórico do documento já não está disponível.");
        }
        return false;
    }
    return true;
}

bool CircuitAssignmentCommandBridge::pushValidatedSnapshot(
    const QVector<CircuitAssignment> &next, const QString &commandText)
{
    if (!isAvailable()) {
        return false;
    }

    m_undoStack->push(new AssignmentSnapshotCommand(
        *m_editor, m_editorLifetime, m_editor->assignments(), next, commandText));
    return true;
}

bool CircuitAssignmentCommandBridge::add(const CircuitAssignment &assignment,
                                         QString *error)
{
    if (!isAvailable(error)) {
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
    if (!isAvailable(error)) {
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
    if (!isAvailable(error)) {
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
