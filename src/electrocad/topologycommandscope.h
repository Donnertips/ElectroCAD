/* SPDX-License-Identifier: GPL-2.0-or-later */
#pragma once

#include <functional>

namespace electrocad {

class TopologyCommandScope final {
public:
    using SuspendCallback = std::function<void(bool)>;
    using RefreshCallback = std::function<void()>;

    TopologyCommandScope(SuspendCallback suspend, RefreshCallback refresh);

    void begin();
    void notifyChanged();
    void end();

    bool isActive() const noexcept;

private:
    SuspendCallback m_suspend;
    RefreshCallback m_refresh;
    int m_depth = 0;
    bool m_dirty = false;
};

class TopologyCommand final {
public:
    explicit TopologyCommand(TopologyCommandScope &scope);
    ~TopologyCommand();

    TopologyCommand(const TopologyCommand &) = delete;
    TopologyCommand &operator=(const TopologyCommand &) = delete;
    TopologyCommand(TopologyCommand &&) = delete;
    TopologyCommand &operator=(TopologyCommand &&) = delete;

private:
    TopologyCommandScope *m_scope;
};

} // namespace electrocad
