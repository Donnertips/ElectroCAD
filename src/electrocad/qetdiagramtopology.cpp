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
    if (m_persistence_error) {
        return;
    }
    if (m_suspended) {
        // A caller may request a refresh while a native QET command is still
        // mutating the scene. Do not lose that request when the command ends.
        m_refresh_deferred = true;
        return;
    }

    // A synchronous reconciliation supersedes any queued scene notification.
    // Invalidate its generation so the event-loop callback cannot emit a
    // second refresh for the same native undo-stack operation.
    if (m_refresh_pending) {
        ++m_refresh_generation;
        m_refresh_pending = false;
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
    if (m_suspended == suspended) {
        return;
    }

    m_suspended = suspended;
    if (!m_suspended && m_refresh_deferred) {
        // The native QUndoStack command has now completed. Queue the
        // deferred scene reconciliation; a command scope may immediately
        // request refreshNow(), which supersedes this queued callback. This
        // keeps standalone suspend/resume users safe without double-emitting
        // refreshed() when the command bridge also performs its final refresh.
        m_refresh_deferred = false;
        scheduleRefresh();
    }
}

void QetDiagramTopology::scheduleRefresh()
{
    if (m_persistence_error) {
        return;
    }
    if (m_suspended) {
        // QGraphicsScene::changed is asynchronous. Remember notifications
        // received inside a command instead of silently dropping them.
        m_refresh_deferred = true;
        return;
    }
    if (m_refresh_pending) {
        return;
    }

    m_refresh_pending = true;
    const std::uint64_t generation = ++m_refresh_generation;
    QTimer::singleShot(0, this, [this, generation]() {
        if (generation != m_refresh_generation) {
            return;
        }
        m_refresh_pending = false;
        if (m_suspended) {
            m_refresh_deferred = true;
            return;
        }
        refreshNow();
    });
}

} // namespace electrocad
