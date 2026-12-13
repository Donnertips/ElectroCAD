/* SPDX-License-Identifier: GPL-2.0-or-later */
#pragma once

#include "circuitassignment.h"
#include "labelcatalog.h"

#include <QByteArray>
#include <QString>
#include <QStringList>
#include <QVector>

namespace electrocad {

enum class CsvDelimiter {
    Comma,
    Semicolon
};

struct LabelExportOptions {
    CsvDelimiter delimiter = CsvDelimiter::Comma;
    bool utf8_bom = true;
};

class LabelExport final {
public:
    // Invalid assignments are omitted and described in errors when supplied.
    // Shared protective devices are emitted once; circuit-specific labels remain.
    static QVector<LabelRecord> fromAssignments(
        const QVector<CircuitAssignment> &assignments,
        QStringList *errors = nullptr);

    static QString labelText(const LabelRecord &record);

    static QString toCsv(const QVector<LabelRecord> &records,
                         CsvDelimiter delimiter = CsvDelimiter::Comma);

    static QByteArray toBytes(const QVector<LabelRecord> &records,
                              const LabelExportOptions &options);
};

} // namespace electrocad
