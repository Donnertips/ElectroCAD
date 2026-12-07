/* SPDX-License-Identifier: GPL-2.0-or-later */
#include "editorcommandbridge.h"

#include "diagram.h"
#include "qetdiagramtopology.h"

#include <QUndoStack>

namespace electrocad {

EditorCommandBridge::EditorCommandBridge(Diagram &diagram, QetDiagramTopology &topology, QObject *parent) :
    QObject(parent),
    m_diagram(&diagram),
    m_topology(&topology),
    m_scope(
        [this](bool suspended) {
            if (m_topology) {
                m_topology->setSuspended(suspended);
            }
        },
        [this]() {
            if (m_topology) {
                m_topology->refreshNow();
            }
        })
{
    connect(&diagram, &QObject::destroyed, this, [this]() {
        m_diagram = nullptr;
    });

    connect(&topology, &QetDiagramTopology::refreshed,
            this, &EditorCommandBridge::topologyRefreshed);

    connect(&diagram.undoStack(), &QUndoStack::indexChanged, this,
            [this](int) { notifyTopologyChanged(); });
}

void EditorCommandBridge::beginTopologyCommand()
{
    m_scope.begin();
}

void EditorCommandBridge::endTopologyCommand()
{
    m_scope.end();
}

void EditorCommandBridge::notifyTopologyChanged()
{
    m_scope.notifyChanged();
}

TopologyCommand EditorCommandBridge::makeTopologyCommand()
{
    return TopologyCommand(m_scope);
}

void EditorCommandBridge::refreshNowForTest()
{
    if (m_topology) {
        m_topology->refreshNow();
    }
}

} // namespace electrocad
