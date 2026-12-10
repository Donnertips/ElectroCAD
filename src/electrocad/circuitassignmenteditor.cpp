/* SPDX-License-Identifier: GPL-2.0-or-later */
#include "circuitassignmenteditor.h"

namespace electrocad {

CircuitAssignmentEditor::CircuitAssignmentEditor(const ElectricalModel *model)
    : model_(model)
{
}

CircuitAssignmentEditor::CircuitAssignmentEditor(const CircuitAssignmentEditor &other)
    : model_(other.model_),
      assignments_(other.assignments_),
      undoStack_(other.undoStack_),
      redoStack_(other.redoStack_)
{
    // A copy is an independent editor instance with its own lifetime token.
}

CircuitAssignmentEditor &CircuitAssignmentEditor::operator=(const CircuitAssignmentEditor &other)
{
    if (this != &other) {
        model_ = other.model_;
        assignments_ = other.assignments_;
        undoStack_ = other.undoStack_;
        redoStack_ = other.redoStack_;
        // Keep this instance's token: commands already in a document history
        // still refer to this editor object, not to the copied-from instance.
    }
    return *this;
}

std::weak_ptr<int> CircuitAssignmentEditor::lifetimeToken() const noexcept
{
    return lifetimeToken_;
}

void CircuitAssignmentEditor::setModel(const ElectricalModel *model) noexcept
{
    model_ = model;
}

void CircuitAssignmentEditor::setAssignments(const QVector<CircuitAssignment> &assignments)
{
    assignments_ = assignments;
    undoStack_.clear();
    redoStack_.clear();
}

bool CircuitAssignmentEditor::check(const CircuitAssignment &assignment, QString *error) const
{
    const QStringList errors = TopologyCircuitMapper::validate(assignment);
    if (!errors.isEmpty()) {
        if (error) {
            *error = errors.join(QLatin1Char(' '));
        }
        return false;
    }

    if (!model_) {
        if (error) {
            *error = QStringLiteral("Não existe modelo elétrico associado.");
        }
        return false;
    }

    return TopologyCircuitMapper::terminalsConnected(*model_,
                                                     assignment.protection_terminal,
                                                     assignment.load_terminal,
                                                     error);
}

int CircuitAssignmentEditor::indexOf(const QString &circuitId) const
{
    for (int index = 0; index < assignments_.size(); ++index) {
        if (assignments_.at(index).circuit_id == circuitId) {
            return index;
        }
    }
    return -1;
}

void CircuitAssignmentEditor::commit(const QVector<CircuitAssignment> &next)
{
    undoStack_.append(assignments_);
    redoStack_.clear();
    assignments_ = next;
}

bool CircuitAssignmentEditor::add(const CircuitAssignment &assignment, QString *error)
{
    if (!check(assignment, error)) {
        return false;
    }
    if (indexOf(assignment.circuit_id) >= 0) {
        if (error) {
            *error = QStringLiteral("O circuito já existe.");
        }
        return false;
    }

    QVector<CircuitAssignment> next = assignments_;
    next.append(assignment);
    commit(next);
    return true;
}

bool CircuitAssignmentEditor::update(const CircuitAssignment &assignment, QString *error)
{
    const int index = indexOf(assignment.circuit_id);
    if (index < 0) {
        if (error) {
            *error = QStringLiteral("O circuito não existe.");
        }
        return false;
    }
    if (!check(assignment, error)) {
        return false;
    }

    QVector<CircuitAssignment> next = assignments_;
    next[index] = assignment;
    commit(next);
    return true;
}

bool CircuitAssignmentEditor::remove(const QString &circuitId, QString *error)
{
    const int index = indexOf(circuitId);
    if (index < 0) {
        if (error) {
            *error = QStringLiteral("O circuito não existe.");
        }
        return false;
    }

    QVector<CircuitAssignment> next = assignments_;
    next.removeAt(index);
    commit(next);
    return true;
}

bool CircuitAssignmentEditor::canUndo() const noexcept
{
    return !undoStack_.isEmpty();
}

bool CircuitAssignmentEditor::canRedo() const noexcept
{
    return !redoStack_.isEmpty();
}

bool CircuitAssignmentEditor::undo()
{
    if (undoStack_.isEmpty()) {
        return false;
    }
    redoStack_.append(assignments_);
    assignments_ = undoStack_.takeLast();
    return true;
}

bool CircuitAssignmentEditor::redo()
{
    if (redoStack_.isEmpty()) {
        return false;
    }
    undoStack_.append(assignments_);
    assignments_ = redoStack_.takeLast();
    return true;
}

const QVector<CircuitAssignment> &CircuitAssignmentEditor::assignments() const noexcept
{
    return assignments_;
}

const CircuitAssignment *CircuitAssignmentEditor::find(const QString &circuitId) const
{
    const int index = indexOf(circuitId);
    return index >= 0 ? &assignments_.at(index) : nullptr;
}

} // namespace electrocad
