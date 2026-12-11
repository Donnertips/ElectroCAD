/* SPDX-License-Identifier: GPL-2.0-or-later */
#pragma once

#include "circuitassignmentblock.h"

#include <QVector>

class Diagram;

namespace electrocad {

// Reads and writes a folio's circuit assignments through the project
// database's foreign blocks, next to the persisted electrical model.
class CircuitAssignmentPersistence final {
public:
    static CircuitAssignmentBlock::Status load(
        Diagram &diagram, QVector<CircuitAssignment> *assignments);

    // Fails, without writing, when the diagram has no project database or
    // when an unreadable circuits block is already stored.
    static bool store(Diagram &diagram,
                      const QVector<CircuitAssignment> &assignments);
};

} // namespace electrocad
