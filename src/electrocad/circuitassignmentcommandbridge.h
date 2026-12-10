/* SPDX-License-Identifier: GPL-2.0-or-later */
#pragma once

#include "circuitassignmenteditor.h"

class QUndoStack;

namespace electrocad {

// Routes assignment edits through the owning document's undo stack. The
// application must pass the same QUndoStack exposed by Diagram.
class CircuitAssignmentCommandBridge final {
public:
    CircuitAssignmentCommandBridge(CircuitAssignmentEditor &editor,
                                   QUndoStack &documentUndoStack);

    bool add(const CircuitAssignment &assignment, QString *error = nullptr);
    bool update(const CircuitAssignment &assignment, QString *error = nullptr);
    bool remove(const QString &circuitId, QString *error = nullptr);

private:
    bool pushValidatedSnapshot(const QVector<CircuitAssignment> &next,
                               const QString &commandText);

    CircuitAssignmentEditor *m_editor;
    QUndoStack *m_undoStack;
};

} // namespace electrocad
