/* SPDX-License-Identifier: GPL-2.0-or-later */
#include "circuitassignment.h"

#include <cmath>
#include <queue>
#include <set>

namespace electrocad {

QStringList TopologyCircuitMapper::validate(const CircuitAssignment &assignment)
{
    QStringList errors;

    if (assignment.circuit_id.trimmed().isEmpty()) {
        errors << QStringLiteral("O circuito requer um identificador.");
    }
    if (assignment.protection_id.trimmed().isEmpty()) {
        errors << QStringLiteral("A proteção requer um identificador.");
    }
    if (assignment.load_id.trimmed().isEmpty()) {
        errors << QStringLiteral("A carga requer um identificador.");
    }
    if (assignment.protection_terminal.component_id.empty()
        || assignment.protection_terminal.terminal_id.empty()) {
        errors << QStringLiteral("O terminal da proteção é inválido.");
    }
    if (assignment.load_terminal.component_id.empty()
        || assignment.load_terminal.terminal_id.empty()) {
        errors << QStringLiteral("O terminal da carga é inválido.");
    }
    // Reject non-finite engineering values explicitly. Comparisons alone
    // do not reject NaN, which can otherwise pass every <= / >= guard.
    const double numericValues[] = {
        assignment.load.power_w,
        assignment.load.power_factor,
        assignment.load.efficiency,
        assignment.load.starting_factor,
        assignment.cable.length_m,
        assignment.cable.cross_section_mm2,
        assignment.cable.min_cross_section_mm2,
        assignment.cable.ambient_temperature_c,
        assignment.protection.rated_current_a,
        assignment.protection.breaking_capacity_ka
    };
    for (double value : numericValues) {
        if (!std::isfinite(value)) {
            errors << QStringLiteral("Os parâmetros numéricos do circuito têm de ser valores finitos.");
            break;
        }
    }

    if (assignment.load.power_w <= 0.0) {
        errors << QStringLiteral("A potência da carga deve ser positiva.");
    }
    if (assignment.load.power_factor <= 0.0 || assignment.load.power_factor > 1.0) {
        errors << QStringLiteral("O fator de potência deve ser superior a 0 e até 1.");
    }
    if (assignment.load.efficiency <= 0.0 || assignment.load.efficiency > 1.0) {
        errors << QStringLiteral("O rendimento deve ser superior a 0 e até 1.");
    }
    if (assignment.load.starting_factor < 1.0) {
        errors << QStringLiteral("O fator de arranque não pode ser inferior a 1.");
    }
    if (assignment.cable.length_m <= 0.0) {
        errors << QStringLiteral("O comprimento do cabo deve ser positivo.");
    }
    if (assignment.cable.cross_section_mm2 < 0.0
        || assignment.cable.min_cross_section_mm2 <= 0.0) {
        errors << QStringLiteral("As secções do cabo têm de ser válidas e a secção mínima positiva.");
    }
    if (assignment.cable.grouped_circuits < 1 || assignment.cable.grouped_circuits > 6) {
        errors << QStringLiteral("O agrupamento deve estar entre 1 e 6 circuitos.");
    }
    if (assignment.protection.rated_current_a <= 0.0) {
        errors << QStringLiteral("A corrente nominal da proteção deve ser positiva.");
    }

    return errors;
}

bool TopologyCircuitMapper::terminalsConnected(const ElectricalModel &model,
                                               const TerminalRef &protection,
                                               const TerminalRef &load,
                                               QString *error)
{
    if (!model.hasTerminal(protection)) {
        if (error) {
            *error = QStringLiteral("O terminal da proteção não existe na topologia.");
        }
        return false;
    }

    if (!model.hasTerminal(load)) {
        if (error) {
            *error = QStringLiteral("O terminal da carga não existe na topologia.");
        }
        return false;
    }

    const ElectricalNet *protectionNet = model.netForTerminal(protection);
    const ElectricalNet *loadNet = model.netForTerminal(load);

    if (protectionNet && loadNet && protectionNet->id == loadNet->id) {
        return true;
    }

    // A real circuit may contain several conductor segments and
    // intermediate terminals (for example a terminal block or junction).
    // Connectivity is therefore a graph-reachability question, not only a
    // direct-edge or pre-grouped-net comparison.
    std::map<TerminalRef, std::vector<TerminalRef>> adjacency;
    for (const Connection &connection : model.connections()) {
        adjacency[connection.from].push_back(connection.to);
        adjacency[connection.to].push_back(connection.from);
    }

    std::queue<TerminalRef> pending;
    std::set<TerminalRef> visited;
    pending.push(protection);
    visited.insert(protection);
    while (!pending.empty()) {
        const TerminalRef current = pending.front();
        pending.pop();
        if (current == load) {
            return true;
        }
        const auto neighbours = adjacency.find(current);
        if (neighbours == adjacency.end()) {
            continue;
        }
        for (const TerminalRef &next : neighbours->second) {
            if (visited.insert(next).second) {
                pending.push(next);
            }
        }
    }

    if (error) {
        *error = QStringLiteral("A proteção e a carga não estão eletricamente ligadas.");
    }
    return false;
}

CircuitDesign TopologyCircuitMapper::createDesign(const ElectricalModel &model,
                                                  const CircuitAssignment &assignment,
                                                  bool *ok,
                                                  QString *error)
{
    if (ok) {
        *ok = false;
    }

    const QStringList errors = validate(assignment);
    if (!errors.isEmpty()) {
        if (error) {
            *error = errors.join(QLatin1Char(' '));
        }
        return CircuitDesign{};
    }

    if (!terminalsConnected(model,
                            assignment.protection_terminal,
                            assignment.load_terminal,
                            error)) {
        return CircuitDesign{};
    }

    CircuitDesign design;
    design.load = assignment.load;
    design.load.id = assignment.load_id;
    design.load.description = assignment.load_description;

    design.cable = assignment.cable;
    design.cable.id = assignment.cable.id.isEmpty()
        ? QStringLiteral("CABLE-%1").arg(assignment.circuit_id)
        : assignment.cable.id;
    design.cable.from_id = assignment.protection_id;
    design.cable.to_id = assignment.load_id;

    design.protection = assignment.protection;
    design.protection.id = assignment.protection_id;

    if (ok) {
        *ok = true;
    }
    return design;
}

} // namespace electrocad
