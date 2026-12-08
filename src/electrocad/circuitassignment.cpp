/* SPDX-License-Identifier: GPL-2.0-or-later */
#include "circuitassignment.h"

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
    if (assignment.protection_terminal.component_id.isEmpty()
        || assignment.protection_terminal.terminal_id.isEmpty()) {
        errors << QStringLiteral("O terminal da proteção é inválido.");
    }
    if (assignment.load_terminal.component_id.isEmpty()
        || assignment.load_terminal.terminal_id.isEmpty()) {
        errors << QStringLiteral("O terminal da carga é inválido.");
    }
    if (assignment.load.power_w <= 0.0) {
        errors << QStringLiteral("A potência da carga deve ser positiva.");
    }
    if (assignment.cable.length_m <= 0.0) {
        errors << QStringLiteral("O comprimento do cabo deve ser positivo.");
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

    for (const Connection &connection : model.connections()) {
        const bool direct = (connection.from == protection && connection.to == load)
            || (connection.from == load && connection.to == protection);
        if (direct) {
            return true;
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
            *error = errors.join(QStringLiteral(" "));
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
