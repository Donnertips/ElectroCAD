/* SPDX-License-Identifier: GPL-2.0-or-later */
#pragma once

#include "circuitassignment.h"

#include <QString>
#include <QStringList>
#include <QVector>

namespace electrocad {

// Pure helpers for the <electrocad-circuits> block that QElectroTech keeps as
// a foreign folio block. They work on the list of foreign blocks so that
// blocks owned by someone else (including <electrocad-model>) are preserved.
class CircuitAssignmentBlock final {
public:
    enum class Status {
        NotFound,
        Restored,
        Invalid
    };

    static QString toBlock(const QVector<CircuitAssignment> &assignments);
    static bool isBlock(const QString &block);

    // Invalid means a circuits block exists but cannot be read; callers must
    // not silently overwrite it.
    static Status restore(const QStringList &blocks,
                          QVector<CircuitAssignment> *assignments);

    // Returns the blocks with any previous circuits block removed and, unless
    // `assignments` is empty, a fresh one appended.
    static QStringList replace(const QStringList &blocks,
                               const QVector<CircuitAssignment> &assignments);
};

} // namespace electrocad
