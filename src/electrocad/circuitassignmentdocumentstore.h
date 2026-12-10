/* SPDX-License-Identifier: GPL-2.0-or-later */
#pragma once

#include "circuitassignment.h"

#include <QVector>

class Diagram;

namespace electrocad {

class CircuitAssignmentDocumentStore final {
public:
    static bool save(Diagram *diagram,
                     const QVector<CircuitAssignment> &assignments);
    static QVector<CircuitAssignment> load(Diagram *diagram, bool *ok = nullptr);
};

} // namespace electrocad
