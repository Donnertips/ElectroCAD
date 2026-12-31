/* SPDX-License-Identifier: GPL-2.0-or-later */
#include "circuitassignmentdocumentsession.h"

#include "circuitassignmentdocumentstore.h"
#include "diagram.h"
#include "qetproject.h"

namespace electrocad {

CircuitAssignmentDocumentSession &CircuitAssignmentDocumentSession::forDiagram(Diagram &diagram)
{
    static const char propertyName[] = "_electrocad_circuit_assignment_session";
    QObject *existing = diagram.property(propertyName).value<QObject *>();
    if (existing) {
        return *static_cast<CircuitAssignmentDocumentSession *>(existing);
    }

    auto *session = new CircuitAssignmentDocumentSession(diagram);
    diagram.setProperty(propertyName, QVariant::fromValue(static_cast<QObject *>(session)));
    return *session;
}

bool CircuitAssignmentDocumentSession::flushPendingPersistence(QETProject &project,
                                                                    QString *error)
{
    if (error) {
        error->clear();
    }
    for (Diagram *diagram : project.diagrams()) {
        if (!diagram) {
            continue;
        }
        static const char propertyName[] = "_electrocad_circuit_assignment_session";
        QObject *existing = diagram->property(propertyName).value<QObject *>();
        if (!existing) {
            continue;
        }

        auto *session = static_cast<CircuitAssignmentDocumentSession *>(existing);
        CircuitAssignmentCommandBridge *bridge = session->commandBridge();
        if (!bridge || !bridge->hasPendingPersistence()) {
            continue;
        }

        QString retryError;
        if (!bridge->retryPendingPersistence(&retryError)) {
            if (error) {
                *error = QStringLiteral("Não é possível fechar o projeto: existem alterações de circuitos por guardar no fólio %1. %2")
                    .arg(diagram->folioIndex() + 1).arg(retryError);
            }
            return false;
        }
    }
    return true;
}

CircuitAssignmentDocumentSession::CircuitAssignmentDocumentSession(Diagram &diagram)
    : QObject(&diagram),
      m_topology(diagram),
      m_editor(&m_topology.model())
{
    m_editor_command_bridge = std::make_unique<EditorCommandBridge>(diagram, m_topology);

    bool loaded = false;
    const QVector<CircuitAssignment> assignments =
        CircuitAssignmentDocumentStore::load(&diagram, &loaded);

    m_assignments_loaded = loaded;
    if (loaded) {
        m_editor.setAssignments(assignments);
        m_command_bridge = std::make_unique<CircuitAssignmentCommandBridge>(
            m_editor,
            diagram.undoStack(),
            [&diagram](const QVector<CircuitAssignment> &snapshot) {
                return CircuitAssignmentDocumentStore::save(&diagram, snapshot);
            });
    } else {
        m_persistence_error = QStringLiteral(
            "Não foi possível carregar as atribuições de circuitos. "
            "A edição foi bloqueada para proteger os dados do projeto.");
    }
}

} // namespace electrocad
