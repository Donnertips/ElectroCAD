/* SPDX-License-Identifier: GPL-2.0-or-later */
#pragma once

#include "electricalmodel.h"
#include "topologycommandscope.h"

#include <QObject>

class Diagram;

namespace electrocad {

class QetDiagramTopology;

class EditorCommandBridge final : public QObject {
    Q_OBJECT

public:
    enum class EditResult {
        Success,
        DiagramUnavailable,
        PersistenceError,
        TerminalNotFound,
        SameTerminal,
        AlreadyConnected,
        ConnectionNotFound,
        InvalidConductor
    };

    explicit EditorCommandBridge(Diagram &diagram, QetDiagramTopology &topology, QObject *parent = nullptr);

    void beginTopologyCommand();
    void endTopologyCommand();
    void notifyTopologyChanged();

    [[nodiscard]] TopologyCommand makeTopologyCommand();

    // Model-addressed editing entry points. They resolve persistent terminal
    // identities to native QET terminals and push native undo commands.
    EditResult connectTerminals(const TerminalRef &from, const TerminalRef &to);
    EditResult disconnectTerminals(const TerminalRef &from, const TerminalRef &to);

    void refreshNowForTest();

signals:
    void topologyRefreshed();

private:
    Diagram *m_diagram;
    QetDiagramTopology *m_topology;
    TopologyCommandScope m_scope;
};

} // namespace electrocad
