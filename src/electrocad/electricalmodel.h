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
    DuplicateConnection,
    ConnectionNotFound
};

struct ElectricalNet {
    std::string id;
    std::vector<TerminalRef> terminals;

    bool operator==(const ElectricalNet &other) const
    {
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
    bool unregisterTerminal(const TerminalRef &terminal);
    ConnectionError connect(const TerminalRef &from, const TerminalRef &to);
    ConnectionError disconnect(const TerminalRef &from, const TerminalRef &to);
    bool hasTerminal(const TerminalRef &terminal) const;
    const std::set<TerminalRef> &terminals() const noexcept { return terminals_; }
    const std::vector<Connection> &connections() const noexcept;

    bool createNet(const std::string &net_id);
    bool removeNet(const std::string &net_id);
    NetError assignTerminalToNet(const TerminalRef &terminal, const std::string &net_id);
    NetError removeTerminalFromNet(const TerminalRef &terminal);
    const ElectricalNet *net(const std::string &net_id) const noexcept;
    const ElectricalNet *netForTerminal(const TerminalRef &terminal) const noexcept;
    const std::map<std::string, ElectricalNet> &nets() const noexcept;

    bool operator==(const ElectricalModel &other) const;
    bool operator!=(const ElectricalModel &other) const { return !(*this == other); }
    ModelChange diff(const ElectricalModel &previous) const;

    QJsonObject toJson() const;
    static ElectricalModel fromJson(const QJsonObject &json, bool *ok = nullptr);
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
