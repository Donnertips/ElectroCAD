/* SPDX-License-Identifier: GPL-2.0-or-later */
#pragma once

#include "circuitassignmentcommandbridge.h"
#include "circuitassignmenteditor.h"
#include "editorcommandbridge.h"
#include "qetdiagramtopology.h"

#include <QObject>
#include <QPointer>
#include <QString>
#include <memory>

class Diagram;
class QETProject;

namespace electrocad {

/**
 * Document-lifetime owner for the circuit-assignment editor state.
 *
 * The window/dialog that presents assignments may be destroyed at any time;
 * this object remains a child of the QET Diagram and therefore keeps the
 * editor referenced by QUndoStack commands alive until the document closes.
 */
class CircuitAssignmentDocumentSession final : public QObject {
public:
    static CircuitAssignmentDocumentSession &forDiagram(Diagram &diagram);

    // Retry every pending circuit-assignment snapshot before the owning project closes.
    // Returns false while any snapshot is still not safely persisted.
    static bool flushPendingPersistence(QETProject &project, QString *error = nullptr);

    CircuitAssignmentDocumentSession(const CircuitAssignmentDocumentSession &) = delete;
    CircuitAssignmentDocumentSession &operator=(const CircuitAssignmentDocumentSession &) = delete;

    QetDiagramTopology &topology() noexcept { return m_topology; }
    CircuitAssignmentEditor &editor() noexcept { return m_editor; }
    CircuitAssignmentCommandBridge *commandBridge() noexcept { return m_command_bridge.get(); }
    EditorCommandBridge *editorCommandBridge() noexcept { return m_editor_command_bridge.get(); }

    bool assignmentsLoaded() const noexcept { return m_assignments_loaded; }
    QString persistenceError() const { return m_persistence_error; }

private:
    explicit CircuitAssignmentDocumentSession(Diagram &diagram);

    QPointer<QETProject> m_project;
    QetDiagramTopology m_topology;
    CircuitAssignmentEditor m_editor;
    std::unique_ptr<CircuitAssignmentCommandBridge> m_command_bridge;
    std::unique_ptr<EditorCommandBridge> m_editor_command_bridge;
    bool m_assignments_loaded = false;
    QString m_persistence_error;
};

} // namespace electrocad
