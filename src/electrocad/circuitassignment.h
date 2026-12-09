/* SPDX-License-Identifier: GPL-2.0-or-later */
#pragma once

#include "circuitdesign.h"
#include "electricalmodel.h"

#include <QString>
#include <QStringList>

namespace electrocad {

struct CircuitAssignment {
    QString circuit_id;
    QString protection_id;
    TerminalRef protection_terminal;
    QString load_id;
    QString load_description;
    TerminalRef load_terminal;
    ElectricalLoad load;
    CableRun cable;
    ProtectiveDevice protection;
};

class TopologyCircuitMapper final {
public:
    static bool terminalsConnected(const ElectricalModel &model,
                                   const TerminalRef &protection,
                                   const TerminalRef &load,
                                   QString *error = nullptr);
    static CircuitDesign createDesign(const ElectricalModel &model,
                                      const CircuitAssignment &assignment,
                                      bool *ok = nullptr,
                                      QString *error = nullptr);
    static QStringList validate(const CircuitAssignment &assignment);
};

} // namespace electrocad
