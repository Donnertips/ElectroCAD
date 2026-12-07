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

    refreshNow();
}

void QetDiagramTopology::refreshNow()
{
    if (m_suspended) {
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
    if (m_refresh_pending || m_suspended) {
        return;
    }

    m_refresh_pending = true;
    QTimer::singleShot(0, this, [this]() {
        m_refresh_pending = false;
        refreshNow();
    });
}

} // namespace electrocad
