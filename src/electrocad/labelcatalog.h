/* SPDX-License-Identifier: GPL-2.0-or-later */
#pragma once

#include <QString>
#include <QVector>

#include "circuitdesign.h"

namespace electrocad {

struct LabelRecord {
    QString type;
    QString identifier;
    QString description;
    QString origin;
    QString destination;
    QString cable;
    QString conductor;
    QString cross_section;
    QString function;
    QString voltage;
    int quantity = 1;
};

class LabelCatalog final {
public:
    static QVector<LabelRecord> fromCircuit(const CircuitDesign &design,
                                            const CircuitDesignResult &result);
    static QString toCsv(const QVector<LabelRecord> &records);
};

} // namespace electrocad
