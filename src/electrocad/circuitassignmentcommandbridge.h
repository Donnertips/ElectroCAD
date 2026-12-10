/* SPDX-License-Identifier: GPL-2.0-or-later */
#pragma once

#include "circuitassignmenteditor.h"

#include <QPointer>

class QUndoStack;

namespace electrocad {

class CircuitAssignmentCommandBridge final {
public:
    CircuitAssignmentCommandBridge(CircuitAssignmentEditor &editor,
                                   QUndoStack &documentUndoStack);

    bool add(const CircuitAssignment &assignment, QString *error = nullptr);
    bool update(const CircuitAssignment &assignment, QString *error = nullptr);
    bool remove(const QString &circuitId, QString *error = nullptr);

private:
    bool isAvailable(QString *error = nullptr) const;
    bool pushValidatedSnapshot(const QVector<CircuitAssignment> &next,
                               const QString &commandText);

    CircuitAssignmentEditor *m_editor;
    std::weak_ptr<int> m_editorLifetime;
    QPointer<QUndoStack> m_undoStack;
};

} // namespace electrocad
