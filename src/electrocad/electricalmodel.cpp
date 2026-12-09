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

    // Nets are first-class topology data too. Report creation/removal and
    // membership changes instead of hiding them behind an empty diff.
    for (const auto &entry : nets_) {
        const auto previousNet = previous.nets_.find(entry.first);
        if (previousNet == previous.nets_.end()) {
            change.added_nets.push_back(entry.second);
            continue;
        }

        const std::set<TerminalRef> currentMembers(
            entry.second.terminals.begin(), entry.second.terminals.end());
        const std::set<TerminalRef> previousMembers(
            previousNet->second.terminals.begin(),
            previousNet->second.terminals.end());
        if (currentMembers != previousMembers) {
            change.modified_nets.push_back({previousNet->second, entry.second});
        }
    }

    for (const auto &entry : previous.nets_) {
        if (nets_.find(entry.first) == nets_.end()) {
            change.removed_nets.push_back(entry.second);
        }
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

    // Version 0 is the original unversioned format. Keep reading it so
    // projects written before schema versioning remain compatible.
    const int schemaVersion = json.contains("schema_version")
        ? (json["schema_version"].isDouble()
               ? json["schema_version"].toInt(-1)
               : -1)
        : 0;
    if (schemaVersion < 0 || schemaVersion > 1) {
        return model;
    }

    if (!json.contains("terminals") || !json["terminals"].isArray()) {
        return model;
    }
    if ((json.contains("connections") && !json["connections"].isArray())
        || (json.contains("nets") && !json["nets"].isArray())) {
        return model;
    }

    const QJsonArray terminals = json["terminals"].toArray();
    for (const QJsonValue &value : terminals) {
        if (!value.isObject()) {
            return ElectricalModel{};
        }
        const QJsonObject t = value.toObject();
        if (!t["component_id"].isString() || !t["terminal_id"].isString()) {
            return ElectricalModel{};
        }
        TerminalRef ref;
        ref.component_id = t["component_id"].toString().toStdString();
        ref.terminal_id = t["terminal_id"].toString().toStdString();
        if (!model.registerTerminal(ref)) {
            return ElectricalModel{};
        }
    }

    if (json.contains("connections")) {
        const QJsonArray connections = json["connections"].toArray();
        for (const QJsonValue &value : connections) {
            if (!value.isObject()) {
                return ElectricalModel{};
            }
            const QJsonObject c = value.toObject();
            if (!c["from_component"].isString()
                || !c["from_terminal"].isString()
                || !c["to_component"].isString()
                || !c["to_terminal"].isString()) {
                return ElectricalModel{};
            }
            TerminalRef from{
                c["from_component"].toString().toStdString(),
                c["from_terminal"].toString().toStdString()
            };
            TerminalRef to{
                c["to_component"].toString().toStdString(),
                c["to_terminal"].toString().toStdString()
            };
            // Evaluate connect exactly once: it mutates the model on success.
            if (model.connect(from, to) != ConnectionError::None) {
                return ElectricalModel{};
            }
        }
    }

    if (json.contains("nets")) {
        const QJsonArray nets = json["nets"].toArray();
        for (const QJsonValue &value : nets) {
            if (!value.isObject()) {
                return ElectricalModel{};
            }
            const QJsonObject n = value.toObject();
            if (!n["id"].isString() || !n["terminals"].isArray()) {
                return ElectricalModel{};
            }
            const std::string net_id = n["id"].toString().toStdString();
            if (!model.createNet(net_id)) {
                return ElectricalModel{};
            }
            const QJsonArray members = n["terminals"].toArray();
            for (const QJsonValue &member : members) {
                if (!member.isObject()) {
                    return ElectricalModel{};
                }
                const QJsonObject t = member.toObject();
                if (!t["component_id"].isString()
                    || !t["terminal_id"].isString()) {
                    return ElectricalModel{};
                }
                TerminalRef ref{
                    t["component_id"].toString().toStdString(),
                    t["terminal_id"].toString().toStdString()
                };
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
