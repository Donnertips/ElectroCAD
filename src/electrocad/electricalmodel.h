/* SPDX-License-Identifier: GPL-2.0-or-later */
#pragma once

#include <map>
#include <set>
#include <string>
#include <utility>
#include <vector>

#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>
#include <QString>

namespace electrocad {

struct TerminalRef {
    std::string component_id;
    std::string terminal_id;

    bool operator<(const TerminalRef &other) const noexcept;
    bool operator==(const TerminalRef &other) const noexcept;
};

struct Connection {
    TerminalRef from;
    TerminalRef to;
};

enum class ConnectionError {
    None,
    EmptyIdentifier,
    UnknownTerminal,
    SelfConnection,
    DuplicateConnection
};

// A net is an electrical node/network. Three or more assigned terminals
// represent a branch without implying any device's internal continuity.
struct ElectricalNet {
    std::string id;
    std::vector<TerminalRef> terminals;

    bool operator==(const ElectricalNet &other) const
    {
        // Membership is a set: the order in which terminals were assigned
        // must not change the identity or equality of an electrical net.
        return id == other.id
            && std::set<TerminalRef>(terminals.begin(), terminals.end())
                == std::set<TerminalRef>(other.terminals.begin(), other.terminals.end());
    }
};

enum class NetError {
    None,
    EmptyIdentifier,
    DuplicateNet,
    UnknownNet,
    UnknownTerminal,
    TerminalAlreadyAssigned,
    TerminalNotAssigned
};

// Structural difference between two topology snapshots. Connections are
// reported with their endpoints in canonical (sorted) order.
struct NetChange {
    ElectricalNet before;
    ElectricalNet after;
};

struct ModelChange {
    std::vector<TerminalRef> added_terminals;
    std::vector<TerminalRef> removed_terminals;
    std::vector<Connection> added_connections;
    std::vector<Connection> removed_connections;
    std::vector<ElectricalNet> added_nets;
    std::vector<ElectricalNet> removed_nets;
    std::vector<NetChange> modified_nets;

    bool empty() const noexcept
    {
        return added_terminals.empty() && removed_terminals.empty()
            && added_connections.empty() && removed_connections.empty()
            && added_nets.empty() && removed_nets.empty()
            && modified_nets.empty();
    }
};

class ElectricalModel final {
public:
    bool registerTerminal(const TerminalRef &terminal);
    ConnectionError connect(const TerminalRef &from, const TerminalRef &to);
    bool hasTerminal(const TerminalRef &terminal) const;
    const std::vector<Connection> &connections() const noexcept;

    bool createNet(const std::string &net_id);
    NetError assignTerminalToNet(const TerminalRef &terminal, const std::string &net_id);
    NetError removeTerminalFromNet(const TerminalRef &terminal);
    const ElectricalNet *net(const std::string &net_id) const noexcept;
    const ElectricalNet *netForTerminal(const TerminalRef &terminal) const noexcept;
    const std::map<std::string, ElectricalNet> &nets() const noexcept;

    // Two models are equal when they hold the same terminals, the same
    // connections (regardless of direction or insertion order) and the same
    // nets with the same members.
    bool operator==(const ElectricalModel &other) const;
    bool operator!=(const ElectricalModel &other) const { return !(*this == other); }

    // Terminals and connections present in this model but not in
    // `previous` (added) and the other way round (removed).
    ModelChange diff(const ElectricalModel &previous) const;

    // Persistence: serialize to JSON and restore from JSON. Round-trip
    // preserves terminals, connections and nets exactly.
    QJsonObject toJson() const;
    static ElectricalModel fromJson(const QJsonObject &json, bool *ok = nullptr);

    // Convenience: restore from a JSON text. Sets *ok to false and returns
    // an empty model if the text is not a JSON object.
    static ElectricalModel fromJsonString(const QString &text, bool *ok = nullptr)
    {
        if (ok) {
            *ok = false;
        }
        const QJsonDocument document = QJsonDocument::fromJson(text.toUtf8());
        if (!document.isObject()) {
            return ElectricalModel{};
        }
        return fromJson(document.object(), ok);
    }

private:
    std::set<TerminalRef> terminals_;
    std::set<std::pair<TerminalRef, TerminalRef>> connection_keys_;
    std::vector<Connection> connections_;
    std::map<std::string, ElectricalNet> nets_;
    std::map<TerminalRef, std::string> terminal_to_net_;
};

} // namespace electrocad
