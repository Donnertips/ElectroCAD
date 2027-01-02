/* SPDX-License-Identifier: GPL-2.0-or-later */
#include "electricalmodel.h"
#include <QJsonArray>
#include <QJsonObject>
#include <cstdlib>
#include <iostream>
using electrocad::ConnectionError;
using electrocad::ElectricalModel;
using electrocad::NetError;
using electrocad::TerminalRef;
namespace {
void require(bool condition, const char *message)
{
    if (!condition) { std::cerr << "FAIL: " << message << '\n'; std::exit(EXIT_FAILURE); }
}
}

void testCanonicalJsonRoundTrip()
{
    ElectricalModel original;
    const TerminalRef a{"Q1", "1"}, b{"Q1", "2"}, c{"X1", "1"};
    require(original.registerTerminal(a), "round-trip register Q1.1");
    require(original.registerTerminal(b), "round-trip register Q1.2");
    require(original.registerTerminal(c), "round-trip register X1.1");
    require(original.connect(b, c) == ConnectionError::None, "round-trip add reversed connection");
    require(original.connect(a, b) == ConnectionError::None, "round-trip add second connection");
    require(original.createNet("N-001"), "round-trip create net");
    require(original.assignTerminalToNet(c, "N-001") == NetError::None, "round-trip assign X1.1");
    require(original.assignTerminalToNet(a, "N-001") == NetError::None, "round-trip assign Q1.1");

    bool ok = false;
    const ElectricalModel restored = ElectricalModel::fromJson(original.toJson(), &ok);
    require(ok, "accept valid versioned electrical model");
    require(restored == original, "preserve terminals, connections and net membership");
    require(restored.toJson() == original.toJson(), "serialize restored model canonically");
}

void testEquivalentGraphInsertionOrdersSerializeIdentically()
{
    const TerminalRef a{"Q1", "1"}, b{"Q1", "2"};
    const TerminalRef c{"X1", "1"}, d{"X2", "1"};

    ElectricalModel forward;
    ElectricalModel reverse;
    for (const TerminalRef &terminal : {a, b, c, d}) {
        require(forward.registerTerminal(terminal), "forward register terminal");
        require(reverse.registerTerminal(terminal), "reverse register terminal");
    }

    require(forward.connect(a, b) == ConnectionError::None,
            "forward add first edge");
    require(forward.connect(b, c) == ConnectionError::None,
            "forward add second edge");
    require(forward.connect(c, d) == ConnectionError::None,
            "forward add third edge");

    require(reverse.connect(d, c) == ConnectionError::None,
            "reverse add third edge with reversed endpoints");
    require(reverse.connect(c, b) == ConnectionError::None,
            "reverse add second edge with reversed endpoints");
    require(reverse.connect(b, a) == ConnectionError::None,
            "reverse add first edge with reversed endpoints");

    require(forward.createNet("NET-001"), "forward create net");
    require(reverse.createNet("NET-001"), "reverse create net");
    for (const TerminalRef &terminal : {a, b, c, d}) {
        require(forward.assignTerminalToNet(terminal, "NET-001") == NetError::None,
                "forward assign net member");
    }
    for (const TerminalRef &terminal : {d, c, b, a}) {
        require(reverse.assignTerminalToNet(terminal, "NET-001") == NetError::None,
                "reverse assign net member");
    }

    require(forward == reverse,
            "equivalent graphs compare equal regardless of insertion order");
    require(forward.toJson() == reverse.toJson(),
            "equivalent graphs serialize to byte-equivalent canonical JSON");
}

void testMalformedJsonIsRejectedAtomically()
{
    ElectricalModel valid;
    const TerminalRef a{"Q1", "1"}, b{"X1", "1"};
    require(valid.registerTerminal(a), "malformed fixture register Q1.1");
    require(valid.registerTerminal(b), "malformed fixture register X1.1");
    require(valid.connect(a, b) == ConnectionError::None, "malformed fixture connect terminals");
    require(valid.createNet("N-001"), "malformed fixture create net");
    require(valid.assignTerminalToNet(a, "N-001") == NetError::None, "malformed fixture assign terminal");
    const QJsonObject baseline = valid.toJson();

    auto rejected = [](const QJsonObject &json, const char *message) {
        bool ok = true;
        const ElectricalModel parsed = ElectricalModel::fromJson(json, &ok);
        require(!ok, message);
        require(parsed.terminals().empty() && parsed.connections().empty() && parsed.nets().empty(),
                "malformed input must not expose a partially parsed model");
    };

    QJsonObject fractionalVersion = baseline;
    fractionalVersion["schema_version"] = 1.5;
    rejected(fractionalVersion, "reject fractional schema version");

    QJsonObject unsupportedVersion = baseline;
    unsupportedVersion["schema_version"] = 2;
    rejected(unsupportedVersion, "reject unsupported schema version");

    QJsonObject danglingConnection = baseline;
    QJsonArray connections = danglingConnection["connections"].toArray();
    QJsonObject edge = connections.first().toObject();
    edge["to_component"] = "MISSING";
    connections[0] = edge;
    danglingConnection["connections"] = connections;
    rejected(danglingConnection, "reject connection to an unknown terminal");

    QJsonObject duplicateEdge = baseline;
    connections = duplicateEdge["connections"].toArray();
    edge = connections.first().toObject();
    QJsonObject reversedEdge;
    reversedEdge["from_component"] = edge["to_component"];
    reversedEdge["from_terminal"] = edge["to_terminal"];
    reversedEdge["to_component"] = edge["from_component"];
    reversedEdge["to_terminal"] = edge["from_terminal"];
    connections.append(reversedEdge);
    duplicateEdge["connections"] = connections;
    rejected(duplicateEdge, "reject duplicate undirected connection");

    QJsonObject duplicateMembership = baseline;
    QJsonArray nets = duplicateMembership["nets"].toArray();
    QJsonObject secondNet;
    secondNet["id"] = "N-002";
    QJsonArray members;
    QJsonObject member;
    member["component_id"] = "Q1";
    member["terminal_id"] = "1";
    members.append(member);
    secondNet["terminals"] = members;
    nets.append(secondNet);
    duplicateMembership["nets"] = nets;
    rejected(duplicateMembership, "reject terminal assigned to multiple nets");
}

int main()
{
    testCanonicalJsonRoundTrip();
    testEquivalentGraphInsertionOrdersSerializeIdentically();
    testMalformedJsonIsRejectedAtomically();
    ElectricalModel model;
    const TerminalRef a{"Q1", "1"}, b{"Q1", "2"}, c{"X1", "1"}, d{"X2", "1"};
    require(model.registerTerminal(a), "register first terminal");
    require(model.registerTerminal(b), "register second terminal");
    require(model.registerTerminal(c), "register third terminal");
    require(model.registerTerminal(d), "register fourth terminal");
    require(!model.registerTerminal(a), "reject duplicate terminal");
    require(!model.registerTerminal({"", "1"}), "reject empty component id");
    require(model.connect(a, c) == ConnectionError::None, "connect registered terminals");
    require(model.connections().size() == 1, "store one connection");
    require(model.connect(c, a) == ConnectionError::DuplicateConnection, "reject duplicate connection");
    require(model.connect(a, a) == ConnectionError::SelfConnection, "reject self connection");
    require(model.connect(a, {"X9", "99"}) == ConnectionError::UnknownTerminal, "reject unknown terminal");
    require(model.connect(a, {"", "2"}) == ConnectionError::EmptyIdentifier, "reject empty endpoint identifier");
    require(model.connections().size() == 1, "invalid connections do not alter model");
    require(!model.createNet(""), "reject empty net identifier");
    require(model.createNet("N-001"), "create electrical net");
    require(model.createNet("N-002"), "create independent electrical net");
    require(!model.createNet("N-001"), "reject duplicate net identifier");
    require(model.assignTerminalToNet(a, "N-404") == NetError::UnknownNet, "reject assignment to unknown net");
    require(model.assignTerminalToNet({"Q9", "1"}, "N-001") == NetError::UnknownTerminal, "reject unknown terminal assignment");
    require(model.assignTerminalToNet(a, "N-001") == NetError::None, "assign first terminal to net");
    require(model.assignTerminalToNet(b, "N-001") == NetError::None, "assign second terminal to net");
    require(model.assignTerminalToNet(c, "N-001") == NetError::None, "assign branch terminal to net");
    require(model.assignTerminalToNet(a, "N-001") == NetError::TerminalAlreadyAssigned, "reject duplicate assignment");
    require(model.assignTerminalToNet(a, "N-002") == NetError::TerminalAlreadyAssigned, "terminal cannot belong to two networks");
    require(model.netForTerminal(d) == nullptr, "unassigned terminal has no net");
    require(model.assignTerminalToNet(d, "N-002") == NetError::None, "assign terminal to independent network");
    require(model.netForTerminal(d) == model.net("N-002"), "independent network membership is preserved");
    const auto *net = model.net("N-001");
    require(net && net->terminals.size() == 3, "net contains three branch terminals");
    require(model.netForTerminal(b) == net, "resolve net from terminal");
    require(model.net("N-404") == nullptr, "unknown net returns null");
    require(model.removeTerminalFromNet(b) == NetError::None, "remove terminal from net");
    require(model.removeTerminalFromNet(b) == NetError::TerminalNotAssigned, "reject repeated removal");
    require(model.netForTerminal(b) == nullptr, "removed terminal has no net");
    require(model.net("N-001")->terminals.size() == 2, "removal updates net membership");
    require(model.removeTerminalFromNet(d) == NetError::None, "remove terminal from independent network");
    require(model.net("N-002")->terminals.empty(), "independent network remains after terminal removal");

    require(model.disconnect(a, c) == ConnectionError::None, "disconnect existing connection");
    require(model.connections().empty(), "disconnect removes edge");
    require(model.disconnect(a, c) == ConnectionError::ConnectionNotFound, "reject disconnect of absent edge");
    require(model.connect(a, c) == ConnectionError::None, "connection can be recreated after disconnect");
    require(model.unregisterTerminal(a), "unregister terminal");
    require(!model.hasTerminal(a), "terminal removed from registry");
    require(model.connections().empty(), "unregister removes all incident connections");
    require(model.netForTerminal(a) == nullptr, "unregister removes net membership");
    require(!model.unregisterTerminal(a), "reject repeated terminal removal");
    require(model.removeNet("N-001"), "remove net");
    require(model.net("N-001") == nullptr, "net no longer exists");
    require(model.netForTerminal(b) == nullptr, "remove net clears terminal assignments");
    require(!model.removeNet("N-404"), "reject removal of unknown net");
    return EXIT_SUCCESS;
}
