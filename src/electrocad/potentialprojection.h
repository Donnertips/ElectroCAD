/* SPDX-License-Identifier: GPL-2.0-or-later */
#pragma once

#include "electricalmodel.h"

#include <QHash>
#include <QString>
#include <QStringList>
#include <QUuid>

#include <map>
#include <vector>

class QETProject;

namespace electrocad {

// Provenance of the type assigned by QElectroTech to one conductor.
enum class PotentialTypeOrigin {
    None,
    ExplicitConductor,
    SourceTerminal
};

struct PotentialWireInfo {
    QUuid conductor_id;
    int group_id = -1; // Native QET group number; session-local, never persisted.
    QString type;
    PotentialTypeOrigin origin = PotentialTypeOrigin::None;
};

struct PotentialGroupSnapshot {
    int native_id = -1; // Native QET group number; session-local, never persisted.
    std::vector<QUuid> conductors;
    std::vector<TerminalRef> terminals;
    std::vector<QString> types;
    bool unknown_extent = false;
    bool incompatible_types = false;
};

struct PotentialProjection {
    bool available = false;
    bool complete = true;
    QString error;
    QStringList warnings;
    std::map<int, PotentialGroupSnapshot> groups;
    QHash<QUuid, PotentialWireInfo> wires;
};

// Read-only projection of QElectroTech's native potential groups. It does not
// persist group numbers and never invents continuity through a device.
class NativePotentialProjection final {
public:
    static PotentialProjection build(QETProject &project);
};

} // namespace electrocad
