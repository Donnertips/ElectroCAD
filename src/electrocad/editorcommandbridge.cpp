/* SPDX-License-Identifier: GPL-2.0-or-later */
#include "editorcommandbridge.h"

#include "diagram.h"
#include "qetdiagramtopology.h"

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

void EditorCommandBridge::refreshNowForTest()
{
    if (m_topology) {
        m_topology->refreshNow();
    }
}

} // namespace electrocad
