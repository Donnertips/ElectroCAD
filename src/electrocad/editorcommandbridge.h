/* SPDX-License-Identifier: GPL-2.0-or-later */
#pragma once

#include <QObject>

#include <functional>

class Diagram;

namespace electrocad {

class QetDiagramTopology;

// Bridges structural editor commands (element/conductor add/remove and
// undo/redo) to QetDiagramTopology. It coalesces multiple commands that
// arrive in the same event-loop iteration into one refreshNow() call.
class EditorCommandBridge final : public QObject {
public:
    explicit EditorCommandBridge(Diagram &diagram, QetDiagramTopology &topology, QObject *parent = nullptr);

    // For tests: force a refresh now, bypassing coalescing.
    void refreshNowForTest();

private:
    void scheduleRefresh();

    Diagram *m_diagram;
    QetDiagramTopology *m_topology;
    bool m_refresh_pending = false;
};

} // namespace electrocad
