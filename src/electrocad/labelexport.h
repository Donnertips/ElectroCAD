/* SPDX-License-Identifier: GPL-2.0-or-later */
#pragma once

#include "circuitassignment.h"
#include "labelcatalog.h"

#include <QByteArray>
#include <QString>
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
    // Labels for every circuit assignment, built on LabelCatalog. The installed
    // cable cross-section is used when set. Records without an identifier and
    // repeated labels (for example a protective device shared by several
    // circuits) are skipped.
    static QVector<LabelRecord> fromAssignments(const QVector<CircuitAssignment> &assignments);

    // Final text of one label, ready to print.
    static QString labelText(const LabelRecord &record);

    // Header in Portuguese plus one CRLF-terminated line per label. With the
    // semicolon delimiter the cross-section uses a decimal comma. Fields are
    // quoted when needed and neutralised against spreadsheet formulas.
    static QString toCsv(const QVector<LabelRecord> &records,
                         CsvDelimiter delimiter = CsvDelimiter::Comma);

    // UTF-8 bytes of toCsv, optionally preceded by a byte order mark so that
    // spreadsheets and label software read accented characters correctly.
    static QByteArray toBytes(const QVector<LabelRecord> &records,
                              const LabelExportOptions &options);
};

} // namespace electrocad
