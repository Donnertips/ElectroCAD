/* SPDX-License-Identifier: GPL-2.0-or-later */
#include "qetdiagramtopology.h"

#include "diagram.h"
#include "qetdiagramadapter.h"

#include <QGraphicsScene>
#include <QTimer>

#include <utility>

namespace electrocad {

QetDiagramTopology::QetDiagramTopology(Diagram &diagram, QObject *parent) :
    QObject(parent),
    m_diagram(&diagram)
{
    connect(&diagram, &QGraphicsScene::changed, this,
            [this](const QList<QRectF> &) { scheduleRefresh(); });
    connect(&diagram, &QObject::destroyed, this, [this]() {
        m_diagram = nullptr;
    });

    ElectricalModel persistedModel;
    const auto persistenceStatus =
        QetDiagramAdapter::loadPersistedModel(diagram, &persistedModel);

    if (persistenceStatus == QetDiagramAdapter::PersistedModelStatus::Restored) {
        m_restored_from_persistence = true;
        // The serialized model is a cached projection, not an independent
        // source of truth. Reconcile it immediately with the native diagram
        // so stale snapshots cannot survive project open until the next edit.
        ElectricalModel diagramModel = QetDiagramAdapter::buildModel(diagram);
        m_persisted_model_mismatch = persistedModel != diagramModel;
        m_model = m_persisted_model_mismatch
            ? std::move(diagramModel)
            : std::move(persistedModel);
        m_revision = 1;
    } else if (persistenceStatus == QetDiagramAdapter::PersistedModelStatus::Invalid) {
        // Do not silently replace a corrupt saved model with a graph snapshot.
        // Keep the error visible to the editor so a future recovery workflow
        // can ask the user before discarding project data.
        m_persistence_error = true;
    } else {
        m_model = QetDiagramAdapter::buildModel(diagram);
        m_revision = 1;
    }
}

void QetDiagramTopology::refreshNow()
{
    if (m_suspended || m_persistence_error) {
        return;
    }

    ElectricalModel next = m_diagram
        ? QetDiagramAdapter::buildModel(*m_diagram)
        : ElectricalModel{};

    if (next == m_model) {
        emit refreshed();
        return;
    }

    m_last_change = next.diff(m_model);
    m_model = std::move(next);
    ++m_revision;

    if (m_changed_callback) {
        m_changed_callback();
    }

    emit refreshed();
}

void QetDiagramTopology::setChangedCallback(std::function<void()> callback)
{
    m_changed_callback = std::move(callback);
}

void QetDiagramTopology::setSuspended(bool suspended)
{
    m_suspended = suspended;
}

void QetDiagramTopology::scheduleRefresh()
{
    if (m_refresh_pending || m_suspended || m_persistence_error) {
        return;
    }

    m_refresh_pending = true;
    QTimer::singleShot(0, this, [this]() {
        m_refresh_pending = false;
        refreshNow();
    });
}

} // namespace electrocad
