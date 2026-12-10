/* SPDX-License-Identifier: GPL-2.0-or-later */
#pragma once

#include "circuitassignment.h"

#include <QString>
#include <QVector>
#include <memory>

namespace electrocad {

class CircuitAssignmentCommandBridge;

class CircuitAssignmentEditor final {
public:
    explicit CircuitAssignmentEditor(const ElectricalModel *model = nullptr);
    CircuitAssignmentEditor(const CircuitAssignmentEditor &other);
    CircuitAssignmentEditor &operator=(const CircuitAssignmentEditor &other);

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
    friend class CircuitAssignmentCommandBridge;

    std::weak_ptr<int> lifetimeToken() const noexcept;
    bool check(const CircuitAssignment &assignment, QString *error) const;
    int indexOf(const QString &circuitId) const;
    void commit(const QVector<CircuitAssignment> &next);

    const ElectricalModel *model_ = nullptr;
    QVector<CircuitAssignment> assignments_;
    QVector<QVector<CircuitAssignment>> undoStack_;
    QVector<QVector<CircuitAssignment>> redoStack_;
    std::shared_ptr<int> lifetimeToken_ = std::make_shared<int>(0);
};

} // namespace electrocad
