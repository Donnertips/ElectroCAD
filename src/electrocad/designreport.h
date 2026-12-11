/* SPDX-License-Identifier: GPL-2.0-or-later */
#pragma once

#include <QJsonDocument>
#include <QJsonObject>
#include <QString>
#include <QStringList>
#include <QVector>

#include "circuitassignment.h"
#include "circuitcatalog.h"
#include "electricalmodel.h"

namespace electrocad {

class DesignReport final {
public:
    static QJsonObject circuitToJson(const CircuitEntry &entry);
    static QString circuitToMarkdown(const CircuitEntry &entry);
    static QJsonObject catalogToJson(const CircuitCatalog &catalog);
    static QString catalogToMarkdown(const CircuitCatalog &catalog);
    static QString toJsonText(const QJsonObject &json);

    // Builds a catalog from the project's circuit assignments. Assignments
    // whose terminals are not connected in the model, or whose design is
    // rejected by the catalog, are skipped and described in `errors`.
    static CircuitCatalog catalogFromAssignments(const ElectricalModel &model,
                                                 const QVector<CircuitAssignment> &assignments,
                                                 QStringList *errors = nullptr);

    // One header line plus one line per circuit; fields are quoted when needed.
    static QString catalogToCsv(const CircuitCatalog &catalog);
};

} // namespace electrocad
