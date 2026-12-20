/* SPDX-License-Identifier: GPL-2.0-or-later */
#pragma once

#include "electricalmodel.h"

#include <QObject>

#include <cstdint>
#include <functional>

class Diagram;

namespace electrocad {

class QetDiagramTopology final : public QObject {
    Q_OBJECT

public:
    explicit QetDiagramTopology(Diagram &diagram, QObject *parent = nullptr);

    const ElectricalModel &model() const noexcept { return m_model; }

    std::uint64_t revision() const noexcept { return m_revision; }

    const ModelChange &lastChange() const noexcept { return m_last_change; }

    bool restoredFromPersistence() const noexcept { return m_restored_from_persistence; }
    bool persistedModelMismatch() const noexcept { return m_persisted_model_mismatch; }
    bool persistenceError() const noexcept { return m_persistence_error; }

    void refreshNow();
    void setChangedCallback(std::function<void()> callback);

    void setSuspended(bool suspended);

signals:
    void refreshed();

private:
    void scheduleRefresh();

    Diagram *m_diagram;
    ElectricalModel m_model;
    ModelChange m_last_change;
    std::uint64_t m_revision = 0;
    std::uint64_t m_refresh_generation = 0;
    std::function<void()> m_changed_callback;
    bool m_refresh_pending = false;
    bool m_refresh_deferred = false;
    bool m_suspended = false;
    bool m_restored_from_persistence = false;
    bool m_persisted_model_mismatch = false;
    bool m_persistence_error = false;
};

} // namespace electrocad
