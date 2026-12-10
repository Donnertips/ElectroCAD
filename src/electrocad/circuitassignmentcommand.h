/* SPDX-License-Identifier: GPL-2.0-or-later */
#pragma once

#include "circuitassignmenteditor.h"

#include <QString>
#include <QUndoCommand>

class QUndoStack;

namespace electrocad {

class CircuitAssignmentCommand final : public QUndoCommand {
public:
    enum class Kind {
        Add,
        Update,
        Remove
    };

    CircuitAssignmentCommand(CircuitAssignmentEditor &editor,
                             Kind kind,
                             const CircuitAssignment &assignment);

    void undo() override;
    void redo() override;

private:
    friend bool pushAddCircuit(QUndoStack &, CircuitAssignmentEditor &,
                               const CircuitAssignment &, QString *);
    friend bool pushUpdateCircuit(QUndoStack &, CircuitAssignmentEditor &,
                                  const CircuitAssignment &, QString *);
    friend bool pushRemoveCircuit(QUndoStack &, CircuitAssignmentEditor &,
                                  const QString &, QString *);

    bool apply(QString *error);

    CircuitAssignmentEditor *m_editor;
    Kind m_kind;
    CircuitAssignment m_assignment;
    bool m_already_applied = false;
};

// Each helper applies the edit first. Only a successful edit is pushed, so a
// rejected edit never reaches the undo stack.
bool pushAddCircuit(QUndoStack &stack,
                    CircuitAssignmentEditor &editor,
                    const CircuitAssignment &assignment,
                    QString *error = nullptr);
bool pushUpdateCircuit(QUndoStack &stack,
                       CircuitAssignmentEditor &editor,
                       const CircuitAssignment &assignment,
                       QString *error = nullptr);
bool pushRemoveCircuit(QUndoStack &stack,
                       CircuitAssignmentEditor &editor,
                       const QString &circuitId,
                       QString *error = nullptr);

} // namespace electrocad
