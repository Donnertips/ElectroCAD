/* SPDX-License-Identifier: GPL-2.0-or-later */
#include "electricalmodel.h"

#include <algorithm>
#include <iterator>
#include <utility>

namespace electrocad {

bool TerminalRef::operator<(const TerminalRef &other) const noexcept
{
    if (component_id != other.component_id) {
        return component_id < other.component_id;
    }
    return terminal_id < other.terminal_id;
}

bool TerminalRef::operator==(const TerminalRef &other) const noexcept
{
    return component_id == other.component_id && terminal_id == other.terminal_id;
}

bool ElectricalModel::registerTerminal(const TerminalRef &terminal)
{
    if (terminal.component_id.empty() || terminal.terminal_id.empty()) {
        return false;
    }
    return terminals_.insert(terminal).second;
}

ConnectionError ElectricalModel::connect(const TerminalRef &from, const TerminalRef &to)
{
    if (from.component_id.empty() || from.terminal_id.empty()
        || to.component_id.empty() || to.terminal_id.empty()) {
        return ConnectionError::EmptyIdentifier;
    }
    if (!hasTerminal(from) || !hasTerminal(to)) {
        return ConnectionError::UnknownTerminal;
    }
    if (from == to) {
        return ConnectionError::SelfConnection;
    }

    const auto ordered = (to < from)
        ? std::make_pair(to, from)
        : std::make_pair(from, to);
    if (!connection_keys_.insert(ordered).second) {
        return ConnectionError::DuplicateConnection;
    }

    connections_.push_back({from, to});
    return ConnectionError::None;
}

bool ElectricalModel::hasTerminal(const TerminalRef &terminal) const
{
    return terminals_.find(terminal) != terminals_.end();
}

const std::vector<Connection> &ElectricalModel::connections() const noexcept
{
    return connections_;
}

bool ElectricalModel::createNet(const std::string &net_id)
{
    if (net_id.empty()) {
        return false;
    }
    return nets_.emplace(net_id, ElectricalNet{net_id, {}}).second;
}

NetError ElectricalModel::assignTerminalToNet(
    const TerminalRef &terminal, const std::string &net_id)
{
    if (terminal.component_id.empty() || terminal.terminal_id.empty() || net_id.empty()) {
        return NetError::EmptyIdentifier;
    }
    const auto net_it = nets_.find(net_id);
    if (net_it == nets_.end()) {
        return NetError::UnknownNet;
    }
    if (!hasTerminal(terminal)) {
        return NetError::UnknownTerminal;
    }
    if (terminal_to_net_.find(terminal) != terminal_to_net_.end()) {
        return NetError::TerminalAlreadyAssigned;
    }

    net_it->second.terminals.push_back(terminal);
    terminal_to_net_.emplace(terminal, net_id);
    return NetError::None;
}

NetError ElectricalModel::removeTerminalFromNet(const TerminalRef &terminal)
{
    if (terminal.component_id.empty() || terminal.terminal_id.empty()) {
        return NetError::EmptyIdentifier;
    }
    if (!hasTerminal(terminal)) {
        return NetError::UnknownTerminal;
    }
    const auto assignment = terminal_to_net_.find(terminal);
    if (assignment == terminal_to_net_.end()) {
        return NetError::TerminalNotAssigned;
    }

    auto net_it = nets_.find(assignment->second);
    if (net_it != nets_.end()) {
        auto &members = net_it->second.terminals;
        members.erase(std::remove(members.begin(), members.end(), terminal), members.end());
    }
    terminal_to_net_.erase(assignment);
    return NetError::None;
}

const ElectricalNet *ElectricalModel::net(const std::string &net_id) const noexcept
{
    const auto it = nets_.find(net_id);
    return it == nets_.end() ? nullptr : &it->second;
}

const ElectricalNet *ElectricalModel::netForTerminal(const TerminalRef &terminal) const noexcept
{
    const auto assignment = terminal_to_net_.find(terminal);
    return assignment == terminal_to_net_.end() ? nullptr : net(assignment->second);
}

const std::map<std::string, ElectricalNet> &ElectricalModel::nets() const noexcept
{
    return nets_;
}

bool ElectricalModel::operator==(const ElectricalModel &other) const
{
    return terminals_ == other.terminals_
        && connection_keys_ == other.connection_keys_
        && nets_ == other.nets_
        && terminal_to_net_ == other.terminal_to_net_;
}

ModelChange ElectricalModel::diff(const ElectricalModel &previous) const
{
    using ConnectionKey = std::pair<TerminalRef, TerminalRef>;

    ModelChange change;

    std::set_difference(terminals_.begin(), terminals_.end(),
                        previous.terminals_.begin(), previous.terminals_.end(),
                        std::back_inserter(change.added_terminals));
    std::set_difference(previous.terminals_.begin(), previous.terminals_.end(),
                        terminals_.begin(), terminals_.end(),
                        std::back_inserter(change.removed_terminals));

    std::vector<ConnectionKey> added;
    std::set_difference(connection_keys_.begin(), connection_keys_.end(),
                        previous.connection_keys_.begin(), previous.connection_keys_.end(),
                        std::back_inserter(added));
    for (const ConnectionKey &key : added) {
        change.added_connections.push_back({key.first, key.second});
    }

    std::vector<ConnectionKey> removed;
    std::set_difference(previous.connection_keys_.begin(), previous.connection_keys_.end(),
                        connection_keys_.begin(), connection_keys_.end(),
                        std::back_inserter(removed));
    for (const ConnectionKey &key : removed) {
        change.removed_connections.push_back({key.first, key.second});
    }

    return change;
}

QJsonObject ElectricalModel::toJson() const
{
    QJsonObject root;
    root["schema_version"] = 1;

    QJsonArray terminals;
    for (const TerminalRef &terminal : terminals_) {
        QJsonObject t;
        t["component_id"] = QString::fromStdString(terminal.component_id);
        t["terminal_id"] = QString::fromStdString(terminal.terminal_id);
        terminals.append(t);
    }
    root["terminals"] = terminals;

    QJsonArray connections;
    for (const Connection &connection : connections_) {
        QJsonObject c;
        c["from_component"] = QString::fromStdString(connection.from.component_id);
        c["from_terminal"] = QString::fromStdString(connection.from.terminal_id);
        c["to_component"] = QString::fromStdString(connection.to.component_id);
        c["to_terminal"] = QString::fromStdString(connection.to.terminal_id);
        connections.append(c);
    }
    root["connections"] = connections;

    QJsonArray nets;
    for (const auto &entry : nets_) {
        QJsonObject n;
        n["id"] = QString::fromStdString(entry.second.id);
        QJsonArray members;
        for (const TerminalRef &terminal : entry.second.terminals) {
            QJsonObject t;
            t["component_id"] = QString::fromStdString(terminal.component_id);
            t["terminal_id"] = QString::fromStdString(terminal.terminal_id);
            members.append(t);
        }
        n["terminals"] = members;
        nets.append(n);
    }
    root["nets"] = nets;

    return root;
}

ElectricalModel ElectricalModel::fromJson(const QJsonObject &json, bool *ok)
{
    ElectricalModel model;
    if (ok) {
        *ok = false;
    }

    // Version 1 is the current format. Documents without a version are
    // accepted as legacy v1 so projects created before versioning still load.
    if (json.contains("schema_version")) {
        const QJsonValue version = json.value("schema_version");
        if (!version.isDouble() || version.toInt(-1) != 1
            || version.toDouble() != 1.0) {
            return ElectricalModel{};
        }
    }

    if (!json.value("terminals").isArray()) {
        return ElectricalModel{};
    }

    const QJsonArray terminals = json.value("terminals").toArray();
    for (const QJsonValue &value : terminals) {
        if (!value.isObject()) {
            return ElectricalModel{};
        }
        const QJsonObject t = value.toObject();
        if (!t.value("component_id").isString()
            || !t.value("terminal_id").isString()) {
            return ElectricalModel{};
        }
        TerminalRef ref;
        ref.component_id = t.value("component_id").toString().toStdString();
        ref.terminal_id = t.value("terminal_id").toString().toStdString();
        if (!model.registerTerminal(ref)) {
            return ElectricalModel{};
        }
    }

    if (json.contains("connections")) {
        if (!json.value("connections").isArray()) {
            return ElectricalModel{};
        }
        const QJsonArray connections = json.value("connections").toArray();
        for (const QJsonValue &value : connections) {
            if (!value.isObject()) {
                return ElectricalModel{};
            }
            const QJsonObject c = value.toObject();
            if (!c.value("from_component").isString()
                || !c.value("from_terminal").isString()
                || !c.value("to_component").isString()
                || !c.value("to_terminal").isString()) {
                return ElectricalModel{};
            }
            TerminalRef from;
            from.component_id = c.value("from_component").toString().toStdString();
            from.terminal_id = c.value("from_terminal").toString().toStdString();
            TerminalRef to;
            to.component_id = c.value("to_component").toString().toStdString();
            to.terminal_id = c.value("to_terminal").toString().toStdString();
            // A serialized model must not contain duplicate or invalid edges.
            // Call connect exactly once: it mutates the model on success.
            if (model.connect(from, to) != ConnectionError::None) {
                return ElectricalModel{};
            }
        }
    }

    if (json.contains("nets")) {
        if (!json.value("nets").isArray()) {
            return ElectricalModel{};
        }
        const QJsonArray nets = json.value("nets").toArray();
        for (const QJsonValue &value : nets) {
            if (!value.isObject()) {
                return ElectricalModel{};
            }
            const QJsonObject n = value.toObject();
            if (!n.value("id").isString() || !n.value("terminals").isArray()) {
                return ElectricalModel{};
            }
            const std::string net_id = n.value("id").toString().toStdString();
            if (!model.createNet(net_id)) {
                return ElectricalModel{};
            }
            const QJsonArray members = n.value("terminals").toArray();
            for (const QJsonValue &member : members) {
                if (!member.isObject()) {
                    return ElectricalModel{};
                }
                const QJsonObject t = member.toObject();
                if (!t.value("component_id").isString()
                    || !t.value("terminal_id").isString()) {
                    return ElectricalModel{};
                }
                TerminalRef ref;
                ref.component_id = t.value("component_id").toString().toStdString();
                ref.terminal_id = t.value("terminal_id").toString().toStdString();
                if (model.assignTerminalToNet(ref, net_id) != NetError::None) {
                    return ElectricalModel{};
                }
            }
        }
    }

    if (ok) {
        *ok = true;
    }
    return model;
}

} // namespace electrocad
