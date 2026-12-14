/* SPDX-License-Identifier: GPL-2.0-or-later */
#include "electricalmodel.h"

#include <cstdlib>
#include <iostream>

using electrocad::ConnectionError;
using electrocad::ElectricalModel;
using electrocad::NetError;
using electrocad::TerminalRef;

namespace {
void require(bool condition, const char *message)
{
    if (!condition) {
        std::cerr << "FAIL: " << message << '\n';
        std::exit(EXIT_FAILURE);
    }
}

ElectricalModel baseModel()
{
    ElectricalModel model;
    model.registerTerminal({"Q1", "1"});
    model.registerTerminal({"Q1", "2"});
    model.registerTerminal({"X1", "1"});
    model.connect({"Q1", "1"}, {"X1", "1"});
    return model;
}
}

int main()
{
    const TerminalRef q1_1{"Q1", "1"};
    const TerminalRef q1_2{"Q1", "2"};
    const TerminalRef x1_1{"X1", "1"};
    const TerminalRef x2_1{"X2", "1"};

    const ElectricalModel first = baseModel();
    const ElectricalModel second = baseModel();
    require(first == second, "identically built models are equal");
    require(!(first != second), "identical models are not different");
    require(first.diff(second).empty(), "identical models have an empty diff");

    ElectricalModel reversed;
    reversed.registerTerminal(x1_1);
    reversed.registerTerminal(q1_2);
    reversed.registerTerminal(q1_1);
    require(reversed.connect(x1_1, q1_1) == ConnectionError::None,
            "connect in reverse direction");
    require(first == reversed, "direction and registration order do not matter");

    ElectricalModel grown = baseModel();
    require(grown.registerTerminal(x2_1), "register extra terminal");
    require(grown.connect(q1_2, x2_1) == ConnectionError::None,
            "connect extra terminal");
    require(grown != first, "added terminal and connection make models differ");

    const auto added = grown.diff(first);
    require(!added.empty(), "growth produces a non-empty diff");
    require(added.added_terminals.size() == 1, "one terminal added");
    require(added.added_terminals.front() == x2_1, "added terminal is X2:1");
    require(added.removed_terminals.empty(), "no terminal removed on growth");
    require(added.added_connections.size() == 1, "one connection added");
    require(added.removed_connections.empty(), "no connection removed on growth");

    const auto removed = first.diff(grown);
    require(removed.removed_terminals.size() == 1, "one terminal removed");
    require(removed.removed_terminals.front() == x2_1, "removed terminal is X2:1");
    require(removed.added_terminals.empty(), "no terminal added on shrink");
    require(removed.removed_connections.size() == 1, "one connection removed");
    require(removed.added_connections.empty(), "no connection added on shrink");

    ElectricalModel without_connection;
    without_connection.registerTerminal(q1_1);
    without_connection.registerTerminal(q1_2);
    without_connection.registerTerminal(x1_1);
    const auto dropped = without_connection.diff(first);
    require(dropped.added_terminals.empty() && dropped.removed_terminals.empty(),
            "terminals unchanged when only a connection is removed");
    require(dropped.removed_connections.size() == 1, "connection removal detected");

    ElectricalModel with_net = baseModel();
    require(with_net.createNet("N-001"), "create net");
    require(with_net.assignTerminalToNet(q1_1, "N-001") == NetError::None,
            "assign first terminal");
    require(with_net != first, "net membership makes models differ");
    const auto net_added = with_net.diff(first);
    require(!net_added.empty(), "net-only change produces a non-empty diff");
    require(net_added.added_nets.size() == 1, "new net is reported");
    require(net_added.added_nets.front().id == "N-001", "added net identity is preserved");
    require(net_added.modified_nets.empty(), "new net is not reported as modified");

    ElectricalModel same_net = baseModel();
    same_net.createNet("N-001");
    same_net.assignTerminalToNet(q1_1, "N-001");
    require(with_net == same_net, "models with identical nets are equal");
    require(with_net.diff(same_net).empty(), "identical net membership has an empty diff");

    ElectricalModel expanded_net = same_net;
    require(expanded_net.assignTerminalToNet(q1_2, "N-001") == NetError::None,
            "add a second terminal to existing net");
    const auto net_modified = expanded_net.diff(same_net);
    require(net_modified.modified_nets.size() == 1,
            "net membership change is reported as a modification");
    require(net_modified.modified_nets.front().before.terminals.size() == 1,
            "modified net contains its previous membership");
    require(net_modified.modified_nets.front().after.terminals.size() == 2,
            "modified net contains its new membership");

    ElectricalModel reverse_membership = baseModel();
    reverse_membership.createNet("N-001");
    reverse_membership.assignTerminalToNet(q1_2, "N-001");
    reverse_membership.assignTerminalToNet(q1_1, "N-001");
    require(expanded_net == reverse_membership,
            "net member assignment order does not affect model equality");
    require(expanded_net.diff(reverse_membership).empty(),
            "same net members in another order produce an empty diff");

    // Serialization is a persistence contract: equivalent electrical graphs
    // must produce byte-stable JSON regardless of conductor direction/order or
    // the order in which terminals were assigned to a net.
    ElectricalModel serializationA;
    ElectricalModel serializationB;
    for (const TerminalRef &terminal : {q1_1, q1_2, x1_1, x2_1}) {
        require(serializationA.registerTerminal(terminal), "register serialization A terminal");
    }
    for (const TerminalRef &terminal : {x2_1, x1_1, q1_2, q1_1}) {
        require(serializationB.registerTerminal(terminal), "register serialization B terminal");
    }
    require(serializationA.connect(q1_1, x1_1) == ConnectionError::None,
            "connect first serialization edge");
    require(serializationA.connect(q1_2, x2_1) == ConnectionError::None,
            "connect second serialization edge");
    require(serializationB.connect(x2_1, q1_2) == ConnectionError::None,
            "connect second serialization edge in reverse order");
    require(serializationB.connect(x1_1, q1_1) == ConnectionError::None,
            "connect first serialization edge in reverse order");
    require(serializationA.createNet("N-DET"), "create deterministic net A");
    require(serializationB.createNet("N-DET"), "create deterministic net B");
    require(serializationA.assignTerminalToNet(q1_1, "N-DET") == NetError::None,
            "assign deterministic net A first terminal");
    require(serializationA.assignTerminalToNet(x2_1, "N-DET") == NetError::None,
            "assign deterministic net A second terminal");
    require(serializationB.assignTerminalToNet(x2_1, "N-DET") == NetError::None,
            "assign deterministic net B second terminal");
    require(serializationB.assignTerminalToNet(q1_1, "N-DET") == NetError::None,
            "assign deterministic net B first terminal");
    require(serializationA.toJson() == serializationB.toJson(),
            "equivalent models serialize to identical canonical JSON");

    const auto net_removed = first.diff(with_net);
    require(net_removed.removed_nets.size() == 1,
            "removed net is reported when comparing against a model without it");

    return EXIT_SUCCESS;
}
