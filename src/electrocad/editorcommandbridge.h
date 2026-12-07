/* SPDX-License-Identifier: GPL-2.0-or-later */
#pragma once

#include "topologycommandscope.h"

#include <QObject>

class Diagram;

namespace electrocad {

class QetDiagramTopology;

class EditorCommandBridge final : public QObject {
    Q_OBJECT

public:
    explicit EditorCommandBridge(Diagram &diagram, QetDiagramTopology &topology, QObject *parent = nullptr);

    void beginTopologyCommand();
    void endTopologyCommand();
    void notifyTopologyChanged();

    [[nodiscard]] TopologyCommand makeTopologyCommand();

    void refreshNowForTest();

signals:
    void topologyRefreshed();

private:
    Diagram *m_diagram;
    QetDiagramTopology *m_topology;
    TopologyCommandScope m_scope;
};

} // namespace electrocad
