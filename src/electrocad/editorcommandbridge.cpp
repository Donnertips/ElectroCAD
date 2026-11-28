/* SPDX-License-Identifier: GPL-2.0-or-later */
#include "editorcommandbridge.h"

#include "diagram.h"
#include "qetdiagramtopology.h"

#include <QTimer>

namespace electrocad {

EditorCommandBridge::EditorCommandBridge(Diagram &diagram, QetDiagramTopology &topology, QObject *parent) :
    QObject(parent),
    m_diagram(&diagram),
    m_topology(&topology)
{
    // Structural changes: element/conductor add/remove and undo/redo.
    // QetDiagramTopology already coalesces QGraphicsScene::changed, but
    // this bridge makes the intent explicit and testable for command-driven
    // edits.
    connect(&diagram, &QObject::destroyed, this, [this]() {
        m_diagram = nullptr;
    });
}

void EditorCommandBridge::refreshNowForTest()
{
    if (m_topology) {
        m_topology->refreshNow();
    }
}

void EditorCommandBridge::scheduleRefresh()
{
    if (m_refresh_pending) {
        return;
    }

    m_refresh_pending = true;
    QTimer::singleShot(0, this, [this]() {
        m_refresh_pending = false;
        if (m_topology) {
            m_topology->refreshNow();
        }
    });
}

} // namespace electrocad
