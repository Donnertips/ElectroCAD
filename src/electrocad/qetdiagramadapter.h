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
    enum class PersistedModelStatus {
        NotFound,
        Restored,
        Invalid
    };

    static ElectricalModel buildModel(const Diagram &diagram);

    // Restore the model block kept by QElectroTech as a foreign folio block.
    // Invalid persisted data is reported distinctly from a missing block so
    // callers never silently replace corrupted project data with a snapshot.
    static PersistedModelStatus loadPersistedModel(
        Diagram &diagram, ElectricalModel *model);

    // Persistence integration seam: serialize the topology snapshot of a
    // diagram to compact JSON, or restore a model previously written by
    // exportModelJson().
    static QString exportModelJson(const Diagram &diagram);
    static ElectricalModel importModelJson(const QString &json, bool *ok = nullptr);
    static bool importModelXml(const QString &xml, ElectricalModel *model);
};

} // namespace electrocad
