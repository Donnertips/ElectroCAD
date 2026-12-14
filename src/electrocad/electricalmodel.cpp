/* SPDX-License-Identifier: GPL-2.0-or-later */
#include "electricalmodel.h"

#include <algorithm>
#include <iterator>
#include <utility>

namespace electrocad {

bool TerminalRef::operator<(const TerminalRef &other) const noexcept
{
    if (component_id != other.component_id) return component_id < other.component_id;
    return terminal_id < other.terminal_id;
}

bool TerminalRef::operator==(const TerminalRef &other) const noexcept
{
    return component_id == other.component_id && terminal_id == other.terminal_id;
}

bool ElectricalModel::registerTerminal(const TerminalRef &terminal)
{
    if (terminal.component_id.empty() || terminal.terminal_id.empty()) return false;
    return terminals_.insert(terminal).second;
}

bool ElectricalModel::unregisterTerminal(const TerminalRef &terminal)
{
    if (!hasTerminal(terminal)) return false;

    const auto assignment = terminal_to_net_.find(terminal);
    if (assignment != terminal_to_net_.end()) {
        auto net_it = nets_.find(assignment->second);
        if (net_it != nets_.end()) {
            auto &members = net_it->second.terminals;
            members.erase(std::remove(members.begin(), members.end(), terminal), members.end());
        }
        terminal_to_net_.erase(assignment);
    }

    for (auto it = connections_.begin(); it != connections_.end();) {
        if (it->from == terminal || it->to == terminal) {
            const auto key = (it->to < it->from)
                ? std::make_pair(it->to, it->from) : std::make_pair(it->from, it->to);
            connection_keys_.erase(key);
            it = connections_.erase(it);
        } else {
            ++it;
        }
    }

    terminals_.erase(terminal);
    return true;
}

ConnectionError ElectricalModel::connect(const TerminalRef &from, const TerminalRef &to)
{
    if (from.component_id.empty() || from.terminal_id.empty()
        || to.component_id.empty() || to.terminal_id.empty()) return ConnectionError::EmptyIdentifier;
    if (!hasTerminal(from) || !hasTerminal(to)) return ConnectionError::UnknownTerminal;
    if (from == to) return ConnectionError::SelfConnection;
    const auto ordered = (to < from) ? std::make_pair(to, from) : std::make_pair(from, to);
    if (!connection_keys_.insert(ordered).second) return ConnectionError::DuplicateConnection;
    connections_.push_back({from, to});
    return ConnectionError::None;
}

ConnectionError ElectricalModel::disconnect(const TerminalRef &from, const TerminalRef &to)
{
    if (from.component_id.empty() || from.terminal_id.empty()
        || to.component_id.empty() || to.terminal_id.empty()) return ConnectionError::EmptyIdentifier;
    if (!hasTerminal(from) || !hasTerminal(to)) return ConnectionError::UnknownTerminal;
    if (from == to) return ConnectionError::SelfConnection;

    const auto ordered = (to < from) ? std::make_pair(to, from) : std::make_pair(from, to);
    if (connection_keys_.erase(ordered) == 0) return ConnectionError::ConnectionNotFound;
    const auto it = std::find_if(connections_.begin(), connections_.end(),
        [&ordered](const Connection &connection) {
            const auto key = (connection.to < connection.from)
                ? std::make_pair(connection.to, connection.from)
                : std::make_pair(connection.from, connection.to);
            return key == ordered;
        });
    if (it != connections_.end()) connections_.erase(it);
    return ConnectionError::None;
}

bool ElectricalModel::hasTerminal(const TerminalRef &terminal) const
{
    return terminals_.find(terminal) != terminals_.end();
}

const std::vector<Connection> &ElectricalModel::connections() const noexcept { return connections_; }

bool ElectricalModel::createNet(const std::string &net_id)
{
    if (net_id.empty()) return false;
    return nets_.emplace(net_id, ElectricalNet{net_id, {}}).second;
}

bool ElectricalModel::removeNet(const std::string &net_id)
{
    const auto it = nets_.find(net_id);
    if (it == nets_.end()) return false;
    for (const TerminalRef &terminal : it->second.terminals) terminal_to_net_.erase(terminal);
    nets_.erase(it);
    return true;
}

NetError ElectricalModel::assignTerminalToNet(const TerminalRef &terminal, const std::string &net_id)
{
    if (terminal.component_id.empty() || terminal.terminal_id.empty() || net_id.empty()) return NetError::EmptyIdentifier;
    const auto net_it = nets_.find(net_id);
    if (net_it == nets_.end()) return NetError::UnknownNet;
    if (!hasTerminal(terminal)) return NetError::UnknownTerminal;
    if (terminal_to_net_.find(terminal) != terminal_to_net_.end()) return NetError::TerminalAlreadyAssigned;
    net_it->second.terminals.push_back(terminal);
    terminal_to_net_.emplace(terminal, net_id);
    return NetError::None;
}

NetError ElectricalModel::removeTerminalFromNet(const TerminalRef &terminal)
{
    if (terminal.component_id.empty() || terminal.terminal_id.empty()) return NetError::EmptyIdentifier;
    if (!hasTerminal(terminal)) return NetError::UnknownTerminal;
    const auto assignment = terminal_to_net_.find(terminal);
    if (assignment == terminal_to_net_.end()) return NetError::TerminalNotAssigned;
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

const std::map<std::string, ElectricalNet> &ElectricalModel::nets() const noexcept { return nets_; }

bool ElectricalModel::operator==(const ElectricalModel &other) const
{
    return terminals_ == other.terminals_ && connection_keys_ == other.connection_keys_
        && nets_ == other.nets_ && terminal_to_net_ == other.terminal_to_net_;
}

ModelChange ElectricalModel::diff(const ElectricalModel &previous) const
{
    using ConnectionKey = std::pair<TerminalRef, TerminalRef>;
    ModelChange change;
    std::set_difference(terminals_.begin(), terminals_.end(), previous.terminals_.begin(), previous.terminals_.end(), std::back_inserter(change.added_terminals));
    std::set_difference(previous.terminals_.begin(), previous.terminals_.end(), terminals_.begin(), terminals_.end(), std::back_inserter(change.removed_terminals));

    std::vector<ConnectionKey> added;
    std::set_difference(connection_keys_.begin(), connection_keys_.end(), previous.connection_keys_.begin(), previous.connection_keys_.end(), std::back_inserter(added));
    for (const auto &key : added) change.added_connections.push_back({key.first, key.second});
    std::vector<ConnectionKey> removed;
    std::set_difference(previous.connection_keys_.begin(), previous.connection_keys_.end(), connection_keys_.begin(), connection_keys_.end(), std::back_inserter(removed));
    for (const auto &key : removed) change.removed_connections.push_back({key.first, key.second});

    for (const auto &entry : nets_) {
        const auto old = previous.nets_.find(entry.first);
        if (old == previous.nets_.end()) { change.added_nets.push_back(entry.second); continue; }
        const std::set<TerminalRef> now(entry.second.terminals.begin(), entry.second.terminals.end());
        const std::set<TerminalRef> before(old->second.terminals.begin(), old->second.terminals.end());
        if (now != before) change.modified_nets.push_back({old->second, entry.second});
    }
    for (const auto &entry : previous.nets_) if (nets_.find(entry.first) == nets_.end()) change.removed_nets.push_back(entry.second);
    return change;
}

QJsonObject ElectricalModel::toJson() const
{
    QJsonObject root;
    root["schema_version"] = 1;
    QJsonArray terminals;
    for (const auto &terminal : terminals_) {
        QJsonObject t; t["component_id"] = QString::fromStdString(terminal.component_id);
        t["terminal_id"] = QString::fromStdString(terminal.terminal_id); terminals.append(t);
    }
    root["terminals"] = terminals;
    // Serialize graph edges in canonical endpoint and edge order. The
    // diagram scene may enumerate conductors in a different order after
    // reload or editing; that must not change the persisted model snapshot.
    using CanonicalConnection = std::pair<TerminalRef, TerminalRef>;
    std::vector<CanonicalConnection> orderedConnections;
    orderedConnections.reserve(connections_.size());
    for (const auto &connection : connections_) {
        if (connection.to < connection.from) {
            orderedConnections.emplace_back(connection.to, connection.from);
        } else {
            orderedConnections.emplace_back(connection.from, connection.to);
        }
    }
    std::sort(orderedConnections.begin(), orderedConnections.end(),
              [](const CanonicalConnection &left, const CanonicalConnection &right) {
                  if (left.first == right.first) return left.second < right.second;
                  return left.first < right.first;
              });

    QJsonArray connections;
    for (const auto &connection : orderedConnections) {
        QJsonObject c; c["from_component"] = QString::fromStdString(connection.first.component_id);
        c["from_terminal"] = QString::fromStdString(connection.first.terminal_id);
        c["to_component"] = QString::fromStdString(connection.second.component_id);
        c["to_terminal"] = QString::fromStdString(connection.second.terminal_id); connections.append(c);
    }
    root["connections"] = connections;
    QJsonArray nets;
    for (const auto &entry : nets_) {
        QJsonObject n; n["id"] = QString::fromStdString(entry.second.id); QJsonArray members;
        std::vector<TerminalRef> orderedMembers = entry.second.terminals;
        std::sort(orderedMembers.begin(), orderedMembers.end());
        for (const auto &terminal : orderedMembers) {
            QJsonObject t; t["component_id"] = QString::fromStdString(terminal.component_id);
            t["terminal_id"] = QString::fromStdString(terminal.terminal_id); members.append(t);
        }
        n["terminals"] = members; nets.append(n);
    }
    root["nets"] = nets;
    return root;
}

ElectricalModel ElectricalModel::fromJson(const QJsonObject &json, bool *ok)
{
    ElectricalModel model;
    if (ok) *ok = false;
    // Unversioned documents are legacy v0. Accept only the exact supported
    // version value; fractional or non-numeric versions must not be truncated.
    if (json.contains("schema_version")) {
        const QJsonValue version = json.value("schema_version");
        if (!version.isDouble() || version.toInt(-1) != 1
            || version.toDouble() != 1.0) {
            return ElectricalModel{};
        }
    }
    if (!json.contains("terminals") || !json["terminals"].isArray()) return model;
    if ((json.contains("connections") && !json["connections"].isArray()) || (json.contains("nets") && !json["nets"].isArray())) return model;
    for (const auto &value : json["terminals"].toArray()) {
        if (!value.isObject()) return ElectricalModel{};
        const auto t = value.toObject();
        if (!t["component_id"].isString() || !t["terminal_id"].isString()) return ElectricalModel{};
        if (!model.registerTerminal({t["component_id"].toString().toStdString(), t["terminal_id"].toString().toStdString()})) return ElectricalModel{};
    }
    for (const auto &value : json["connections"].toArray()) {
        if (!value.isObject()) return ElectricalModel{};
        const auto c = value.toObject();
        if (!c["from_component"].isString() || !c["from_terminal"].isString() || !c["to_component"].isString() || !c["to_terminal"].isString()) return ElectricalModel{};
        const TerminalRef from{c["from_component"].toString().toStdString(), c["from_terminal"].toString().toStdString()};
        const TerminalRef to{c["to_component"].toString().toStdString(), c["to_terminal"].toString().toStdString()};
        if (model.connect(from, to) != ConnectionError::None) return ElectricalModel{};
    }
    for (const auto &value : json["nets"].toArray()) {
        if (!value.isObject()) return ElectricalModel{};
        const auto n = value.toObject();
        if (!n["id"].isString() || !n["terminals"].isArray()) return ElectricalModel{};
        const std::string id = n["id"].toString().toStdString();
        if (!model.createNet(id)) return ElectricalModel{};
        for (const auto &member : n["terminals"].toArray()) {
            if (!member.isObject()) return ElectricalModel{};
            const auto t = member.toObject();
            if (!t["component_id"].isString() || !t["terminal_id"].isString()) return ElectricalModel{};
            if (model.assignTerminalToNet({t["component_id"].toString().toStdString(), t["terminal_id"].toString().toStdString()}, id) != NetError::None) return ElectricalModel{};
        }
    }
    if (ok) *ok = true;
    return model;
}

} // namespace electrocad
