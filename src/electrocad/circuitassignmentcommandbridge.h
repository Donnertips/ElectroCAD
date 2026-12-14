/* SPDX-License-Identifier: GPL-2.0-or-later */
#pragma once

#include "circuitassignmenteditor.h"

#include <QPointer>
#include <functional>

class QUndoStack;

namespace electrocad {

struct CircuitAssignmentPersistenceState {
    QVector<CircuitAssignment> pendingSnapshot;
    bool dirty = false;
};

class CircuitAssignmentCommandBridge final {
public:
    using PersistenceCallback = std::function<bool(const QVector<CircuitAssignment> &)>;

    CircuitAssignmentCommandBridge(CircuitAssignmentEditor &editor,
                                   QUndoStack &documentUndoStack,
                                   PersistenceCallback persist = {});

    bool add(const CircuitAssignment &assignment, QString *error = nullptr);
    bool update(const CircuitAssignment &assignment, QString *error = nullptr);
    bool remove(const QString &circuitId, QString *error = nullptr);
    bool hasPendingPersistence() const noexcept;
    bool retryPendingPersistence(QString *error = nullptr);

private:
    bool isAvailable(QString *error = nullptr) const;
    bool pushValidatedSnapshot(const QVector<CircuitAssignment> &next,
                               const QString &commandText, QString *error);

    CircuitAssignmentEditor *m_editor;
    std::weak_ptr<int> m_editorLifetime;
    QPointer<QUndoStack> m_undoStack;
    PersistenceCallback m_persist;
    std::shared_ptr<CircuitAssignmentPersistenceState> m_persistenceState;
};

} // namespace electrocad
