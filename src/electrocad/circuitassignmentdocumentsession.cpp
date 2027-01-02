/* SPDX-License-Identifier: GPL-2.0-or-later */
#include "circuitassignmentdocumentsession.h"

#include "circuitassignmentdocumentstore.h"
#include "diagram.h"
#include "qetproject.h"

#include <QList>

namespace electrocad {
namespace {

QList<QPointer<CircuitAssignmentDocumentSession>> &documentSessions()
{
    static QList<QPointer<CircuitAssignmentDocumentSession>> sessions;
    return sessions;
}

} // namespace

CircuitAssignmentDocumentSession &CircuitAssignmentDocumentSession::forDiagram(Diagram &diagram)
{
    static const char propertyName[] = "_electrocad_circuit_assignment_session";
    QObject *existing = diagram.property(propertyName).value<QObject *>();
    if (existing) {
        return *static_cast<CircuitAssignmentDocumentSession *>(existing);
    }

    auto *session = new CircuitAssignmentDocumentSession(diagram);
    auto &sessions = documentSessions();
    for (auto it = sessions.begin(); it != sessions.end();) {
        if (it->isNull()) {
            it = sessions.erase(it);
        } else {
            ++it;
        }
    }
    sessions.append(session);
    diagram.setProperty(propertyName, QVariant::fromValue(static_cast<QObject *>(session)));
    return *session;
}

bool CircuitAssignmentDocumentSession::flushPendingPersistence(QETProject &project,
                                                                    QString *error)
{
    if (error) {
        error->clear();
    }

    // A removed folio is no longer returned by project.diagrams(), but QET's
    // RemoveDiagramCommand deliberately keeps its Diagram alive for Undo.
    // Track document sessions independently of the active folio list so a
    // pending snapshot cannot be mistaken for a successful project flush.
    for (const auto &sessionPointer : documentSessions()) {
        auto *session = sessionPointer.data();
        if (!session || session->m_project != &project) {
            continue;
        }

        auto *diagram = static_cast<Diagram *>(session->parent());
        if (!diagram) {
            continue;
        }

        CircuitAssignmentCommandBridge *bridge = session->commandBridge();
        if (!bridge || !bridge->hasPendingPersistence()) {
            continue;
        }

        QString retryError;
        if (!bridge->retryPendingPersistence(&retryError)) {
            const QString folio = diagram->folioIndex() >= 0
                ? QString::number(diagram->folioIndex() + 1)
                : QStringLiteral("removido");
            if (error) {
                *error = QStringLiteral("Não é possível fechar o projeto: existem alterações de circuitos por guardar no fólio %1. %2")
                    .arg(folio, retryError);
            }
            return false;
        }
    }
    return true;
}

CircuitAssignmentDocumentSession::CircuitAssignmentDocumentSession(Diagram &diagram)
    : QObject(&diagram),
      m_project(diagram.project()),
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
