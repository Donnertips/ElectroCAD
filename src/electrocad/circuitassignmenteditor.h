/* SPDX-License-Identifier: GPL-2.0-or-later */
#pragma once

#include "circuitassignment.h"

#include <QString>
#include <QVector>

namespace electrocad {

class CircuitAssignmentEditor final {
public:
    explicit CircuitAssignmentEditor(const ElectricalModel *model = nullptr);

    void setModel(const ElectricalModel *model) noexcept;
    void setAssignments(const QVector<CircuitAssignment> &assignments);

    bool add(const CircuitAssignment &assignment, QString *error = nullptr);
    bool update(const CircuitAssignment &assignment, QString *error = nullptr);
    bool remove(const QString &circuitId, QString *error = nullptr);

    bool canUndo() const noexcept;
    bool canRedo() const noexcept;
    bool undo();
    bool redo();

    const QVector<CircuitAssignment> &assignments() const noexcept;
    const CircuitAssignment *find(const QString &circuitId) const;

private:
    bool check(const CircuitAssignment &assignment, QString *error) const;
    int indexOf(const QString &circuitId) const;
    void commit(const QVector<CircuitAssignment> &next);

    const ElectricalModel *model_ = nullptr;
    QVector<CircuitAssignment> assignments_;
    QVector<QVector<CircuitAssignment>> undoStack_;
    QVector<QVector<CircuitAssignment>> redoStack_;
};

} // namespace electrocad
