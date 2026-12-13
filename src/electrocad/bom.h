/* SPDX-License-Identifier: GPL-2.0-or-later */
#pragma once

#include "circuitassignment.h"
#include "labelexport.h"

#include <QByteArray>
#include <QString>
#include <QStringList>
#include <QVector>

namespace electrocad {

struct BomLine {
    QString category;
    QString description;
    double quantity = 0.0;
    QString unit;
    QStringList circuits;
};

class BillOfMaterials final {
public:
    // Technical quantities only: no manufacturer references or prices.
    // Cables are grouped by installed cross-section (total length in m),
    // protective devices by rating, breaking capacity and curve, loads by
    // description and power. Cables without a positive length are skipped.
    static QVector<BomLine> fromAssignments(const QVector<CircuitAssignment> &assignments);

    // One header line plus one line per BOM line. Fields are quoted when
    // needed and neutralised against spreadsheet formula injection. With the
    // semicolon delimiter the quantities use a decimal comma.
    static QString toCsv(const QVector<BomLine> &lines,
                         CsvDelimiter delimiter = CsvDelimiter::Comma);

    // UTF-8 bytes of toCsv, optionally preceded by a byte order mark so that
    // spreadsheets read accented characters correctly.
    static QByteArray toBytes(const QVector<BomLine> &lines,
                              const LabelExportOptions &options);
};

} // namespace electrocad
