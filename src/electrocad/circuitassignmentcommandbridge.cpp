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
                              const QString &text,
                              CircuitAssignmentCommandBridge::PersistenceCallback persist,
                              std::shared_ptr<CircuitAssignmentPersistenceState> persistenceState,
                              bool skipFirstRedoPersistence)
        : m_editor(&editor),
          m_editorLifetime(std::move(editorLifetime)),
          m_before(std::move(before)),
          m_after(std::move(after)),
          m_persist(std::move(persist)),
          m_persistenceState(std::move(persistenceState)),
          m_skipFirstRedoPersistence(skipFirstRedoPersistence)
    {
        setText(text);
    }

    void undo() override
    {
        if (!m_editorLifetime.expired()) {
            m_editor->setAssignments(m_before);
            persistSnapshot(m_before);
        }
    }

    void redo() override
    {
        if (m_editorLifetime.expired()) return;
        m_editor->setAssignments(m_after);
        if (m_skipFirstRedoPersistence) {
            m_skipFirstRedoPersistence = false;
            return;
        }
        persistSnapshot(m_after);
    }

private:
    void persistSnapshot(const QVector<CircuitAssignment> &snapshot)
    {
        if (!m_persist) return;
        if (m_persist(snapshot)) {
            m_persistenceState->pendingSnapshot.clear();
            m_persistenceState->dirty = false;
        } else {
            m_persistenceState->pendingSnapshot = snapshot;
            m_persistenceState->dirty = true;
        }
    }

    CircuitAssignmentEditor *m_editor;
    std::weak_ptr<int> m_editorLifetime;
    QVector<CircuitAssignment> m_before;
    QVector<CircuitAssignment> m_after;
    CircuitAssignmentCommandBridge::PersistenceCallback m_persist;
    std::shared_ptr<CircuitAssignmentPersistenceState> m_persistenceState;
    bool m_skipFirstRedoPersistence = false;
};

} // namespace

CircuitAssignmentCommandBridge::CircuitAssignmentCommandBridge(
    CircuitAssignmentEditor &editor, QUndoStack &documentUndoStack,
    PersistenceCallback persist)
    : m_editor(&editor),
      m_editorLifetime(editor.lifetimeToken()),
      m_undoStack(&documentUndoStack),
      m_persist(std::move(persist)),
      m_persistenceState(std::make_shared<CircuitAssignmentPersistenceState>())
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
    const QVector<CircuitAssignment> &next, const QString &commandText,
    QString *error)
{
    if (!isAvailable()) {
        return false;
    }

    if (m_persist && !m_persist(next)) {
        if (error) {
            *error = QStringLiteral("Não foi possível guardar as atribuições de circuitos no projeto. A alteração não foi aplicada.");
        }
        return false;
    }
    // A successful write of the new complete snapshot also supersedes any
    // previously pending undo/redo snapshot.
    m_persistenceState->pendingSnapshot.clear();
    m_persistenceState->dirty = false;

    m_undoStack->push(new AssignmentSnapshotCommand(
        *m_editor, m_editorLifetime, m_editor->assignments(), next, commandText,
        m_persist, m_persistenceState, true));
    return true;
}

bool CircuitAssignmentCommandBridge::hasPendingPersistence() const noexcept
{
    return m_persistenceState && m_persistenceState->dirty;
}

bool CircuitAssignmentCommandBridge::retryPendingPersistence(QString *error)
{
    if (!isAvailable(error)) return false;
    if (!hasPendingPersistence()) return true;
    if (!m_persist || !m_persist(m_persistenceState->pendingSnapshot)) {
        if (error) *error = QStringLiteral("Não foi possível guardar a última alteração. O histórico e o estado em memória foram mantidos; tenta novamente.");
        return false;
    }
    m_persistenceState->pendingSnapshot.clear();
    m_persistenceState->dirty = false;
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
                                 QStringLiteral("Adicionar circuito"), error);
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
                                 QStringLiteral("Editar circuito"), error);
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
                                 QStringLiteral("Remover circuito"), error);
}

} // namespace electrocad
