/* SPDX-License-Identifier: GPL-2.0-or-later */
#include "topologycommandscope.h"

#include <utility>

namespace electrocad {

TopologyCommandScope::TopologyCommandScope(SuspendCallback suspend, RefreshCallback refresh) :
    m_suspend(std::move(suspend)),
    m_refresh(std::move(refresh))
{
}

void TopologyCommandScope::begin()
{
    if (m_depth == 0 && m_suspend) {
        m_suspend(true);
    }

    ++m_depth;
}

void TopologyCommandScope::notifyChanged()
{
    if (m_depth == 0) {
        if (m_refresh) {
            m_refresh();
        }
        return;
    }

    m_dirty = true;
}

void TopologyCommandScope::end()
{
    if (m_depth == 0) {
        return;
    }

    --m_depth;
    if (m_depth > 0) {
        return;
    }

    if (m_suspend) {
        m_suspend(false);
    }

    if (m_dirty && m_refresh) {
        m_refresh();
    }

    m_dirty = false;
}

bool TopologyCommandScope::isActive() const noexcept
{
    return m_depth > 0;
}

TopologyCommand::TopologyCommand(TopologyCommandScope &scope) :
    m_scope(&scope)
{
    m_scope->begin();
}

TopologyCommand::~TopologyCommand()
{
    if (m_scope) {
        m_scope->end();
    }
}

} // namespace electrocad
