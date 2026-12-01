/* SPDX-License-Identifier: GPL-2.0-or-later */
#pragma once

#include "electricalmodel.h"

#include <QString>

class Diagram;

namespace electrocad {

// Builds a read-only electrical topology snapshot from QElectroTech's native
// diagram objects. Only explicit conductor endpoints are treated as
// electrically connected; device-internal continuity is deliberately not
// inferred here.
class QetDiagramAdapter final {
public:
    static ElectricalModel buildModel(const Diagram &diagram);

    // Persistence integration seam: serialize the topology snapshot of a
    // diagram to compact JSON, or restore a model previously written by
    // exportModelJson(). These are the single entry points the diagram
    // save/load path should call.
    static QString exportModelJson(const Diagram &diagram);
    static ElectricalModel importModelJson(const QString &json, bool *ok = nullptr);
};

} // namespace electrocad
