/* SPDX-License-Identifier: GPL-2.0-or-later */
#include "editorcommandbridge.h"

#include "diagram.h"
#include "diagramcontent.h"
#include "qetdiagramtopology.h"
#include "qetgraphicsitem/conductor.h"
#include "qetgraphicsitem/element.h"
#include "qetgraphicsitem/terminal.h"
#include "undocommand/addgraphicsobjectcommand.h"
#include "undocommand/deleteqgraphicsitemcommand.h"

#include <QUndoStack>
#include <QUuid>


namespace electrocad {
namespace {

QString uuidText(const QUuid &uuid)
{
    return uuid.toString(QUuid::WithoutBraces);
}

Terminal *resolveTerminal(Diagram *diagram, const TerminalRef &reference)
{
    if (!diagram || reference.component_id.empty() || reference.terminal_id.empty()) {
        return nullptr;
    }

    const QString componentId = QString::fromStdString(reference.component_id);
    const QString terminalId = QString::fromStdString(reference.terminal_id);
    for (Element *element : diagram->elements()) {
        if (!element || uuidText(element->uuid()) != componentId) {
            continue;
        }
        for (Terminal *terminal : element->terminals()) {
            if (terminal && uuidText(terminal->stableUuid()) == terminalId) {
                return terminal;
            }
        }
        return nullptr;
    }
    return nullptr;
}

bool samePair(const Conductor *conductor, const TerminalRef &from,
              const TerminalRef &to)
{
    if (!conductor || !conductor->terminal1 || !conductor->terminal2) {
        return false;
    }

    const auto refFor = [](Terminal *terminal) {
        Element *element = terminal ? terminal->parentElement() : nullptr;
        if (!element) {
            return TerminalRef{};
        }
        return TerminalRef{
            uuidText(element->uuid()).toStdString(),
            uuidText(terminal->stableUuid()).toStdString()
        };
    };

    const TerminalRef first = refFor(conductor->terminal1);
    const TerminalRef second = refFor(conductor->terminal2);
    return (first == from && second == to) || (first == to && second == from);
}

} // namespace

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

EditorCommandBridge::EditResult EditorCommandBridge::connectTerminals(
    const TerminalRef &from, const TerminalRef &to)
{
    if (!m_diagram) {
        return EditResult::DiagramUnavailable;
    }
    if (m_topology && m_topology->persistenceError()) {
        return EditResult::PersistenceError;
    }
    if (from == to) {
        return EditResult::SameTerminal;
    }

    Terminal *first = resolveTerminal(m_diagram, from);
    Terminal *second = resolveTerminal(m_diagram, to);
    if (!first || !second) {
        return EditResult::TerminalNotFound;
    }

    for (Conductor *existing : m_diagram->conductors()) {
        if (samePair(existing, from, to)) {
            return EditResult::AlreadyConnected;
        }
    }

    auto *conductor = new Conductor(first, second);
    // The pinned QElectroTech version has no Conductor::isValid().
    // Validate the terminal pointers used by the topology adapter instead.
    if (!conductor->terminal1 || !conductor->terminal2) {
        delete conductor;
        return EditResult::InvalidConductor;
    }

    auto scope = makeTopologyCommand();
    m_diagram->undoStack().push(
        new AddGraphicsObjectCommand(conductor, m_diagram, QPointF()));
    return EditResult::Success;
}

EditorCommandBridge::EditResult EditorCommandBridge::disconnectTerminals(
    const TerminalRef &from, const TerminalRef &to)
{
    if (!m_diagram) {
        return EditResult::DiagramUnavailable;
    }
    if (m_topology && m_topology->persistenceError()) {
        return EditResult::PersistenceError;
    }
    if (from == to) {
        return EditResult::SameTerminal;
    }

    Conductor *match = nullptr;
    for (Conductor *conductor : m_diagram->conductors()) {
        if (samePair(conductor, from, to)) {
            match = conductor;
            break;
        }
    }
    if (!match) {
        return EditResult::ConnectionNotFound;
    }

    DiagramContent content;
    content.m_other_conductors.append(match);
    auto scope = makeTopologyCommand();
    m_diagram->undoStack().push(
        new DeleteQGraphicsItemCommand(m_diagram, content));
    return EditResult::Success;
}

void EditorCommandBridge::refreshNowForTest()
{
    if (m_topology) {
        m_topology->refreshNow();
    }
}

} // namespace electrocad
