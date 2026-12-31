/* SPDX-License-Identifier: GPL-2.0-or-later */
#include "potentialprojection.h"

#include "dataBase/projectdatabase.h"
#include "diagram.h"
#include "qetproject.h"
#include "qetgraphicsitem/conductor.h"
#include "qetgraphicsitem/element.h"
#include "qetgraphicsitem/terminal.h"

#include <properties/potentialtypes.h>

#include <algorithm>

namespace electrocad {
namespace {

QString uuidString(const QUuid &uuid)
{
    return uuid.toString(QUuid::WithoutBraces);
}

void addTerminal(PotentialGroupSnapshot &group, Terminal *terminal)
{
    if (!terminal || !terminal->parentElement()) {
        return;
    }

    const QUuid componentUuid = terminal->parentElement()->uuid();
    const QUuid terminalUuid = terminal->stableUuid();
    if (componentUuid.isNull() || terminalUuid.isNull()) {
        return;
    }

    const QString component = uuidString(componentUuid);
    const QString pin = uuidString(terminalUuid);

    const TerminalRef reference{component.toStdString(), pin.toStdString()};
    if (std::find(group.terminals.begin(), group.terminals.end(), reference)
        == group.terminals.end()) {
        group.terminals.push_back(reference);
    }
}

} // namespace

PotentialProjection NativePotentialProjection::build(QETProject &project)
{
    // Rebuild on demand from the live native database; no stale ElectroCAD cache.
    PotentialProjection projection;
    projectDataBase *database = project.dataBase();
    if (!database) {
        projection.error = QStringLiteral("O projeto não disponibiliza a base de dados nativa.");
        return projection;
    }

    // QElectroTech owns the grouping rules, including reports, junctions and
    // terminal-strip behavior. Never recreate these rules in ElectroCAD.
    const projectDataBase::PotentialGroups nativeGroups = database->potentialGroups();
    const PotentialTypes &potentialTypes = project.potentialTypes();
    const PotentialTypes::Mode mode = potentialTypes.mode();

    for (Diagram *diagram : project.diagrams()) {
        if (!diagram) {
            continue;
        }

        for (Conductor *conductor : diagram->conductors()) {
            if (!conductor || !conductor->terminal1 || !conductor->terminal2) {
                projection.complete = false;
                projection.warnings << QStringLiteral("Existe um condutor sem dois terminais válidos.");
                continue;
            }

            const QUuid wireId = conductor->uuid();
            const auto nativeGroup = nativeGroups.group_of.constFind(wireId);
            if (nativeGroup == nativeGroups.group_of.constEnd()) {
                // A wire absent from the native answer is unknown, not a
                // reason to manufacture a local potential group.
                projection.complete = false;
                projection.warnings << QStringLiteral(
                    "O QElectroTech ainda não disponibilizou o potencial do condutor %1.")
                    .arg(uuidString(wireId));
                continue;
            }

            const int groupId = nativeGroup.value();
            PotentialGroupSnapshot &group = projection.groups[groupId];
            group.native_id = groupId;
            group.unknown_extent = nativeGroups.unknown.contains(groupId);
            if (group.unknown_extent && group.conductors.empty()) {
                projection.complete = false;
                projection.warnings << QStringLiteral(
                    "O grupo de potencial nativo %1 tem extensão desconhecida.")
                    .arg(groupId);
            }
            group.conductors.push_back(wireId);
            const std::size_t terminalCount = group.terminals.size();
            addTerminal(group, conductor->terminal1);
            addTerminal(group, conductor->terminal2);
            if (group.terminals.size() < terminalCount + 2) {
                // Shared terminals are valid, but missing terminal identities
                // must never be silently represented as a complete snapshot.
                const bool firstKnown = conductor->terminal1->parentElement()
                    && !conductor->terminal1->stableUuid().isNull();
                const bool secondKnown = conductor->terminal2->parentElement()
                    && !conductor->terminal2->stableUuid().isNull();
                if (!firstKnown || !secondKnown) {
                    projection.complete = false;
                    projection.warnings << QStringLiteral(
                        "O condutor %1 contém um terminal sem identidade estável.")
                        .arg(uuidString(wireId));
                }
            }

            const QString explicitType = conductor->properties().m_potential_type;
            QString effectiveType;
            PotentialTypeOrigin origin = PotentialTypeOrigin::None;
            if (mode != PotentialTypes::Mode::Off) {
                if (!explicitType.isEmpty()) {
                    effectiveType = explicitType;
                    origin = PotentialTypeOrigin::ExplicitConductor;
                } else if (mode == PotentialTypes::Mode::AtSource) {
                    effectiveType = project.derivedPotentialType(wireId);
                    if (!effectiveType.isEmpty()) {
                        origin = PotentialTypeOrigin::SourceTerminal;
                    }
                }
            }

            PotentialWireInfo wireInfo;
            wireInfo.conductor_id = wireId;
            wireInfo.group_id = groupId;
            wireInfo.type = effectiveType;
            wireInfo.origin = origin;
            projection.wires.insert(wireId, wireInfo);

            if (!effectiveType.isEmpty()
                && std::find(group.types.begin(), group.types.end(), effectiveType)
                    == group.types.end()) {
                group.types.push_back(effectiveType);
            }
        }
    }

    for (auto &entry : projection.groups) {
        PotentialGroupSnapshot &group = entry.second;
        std::sort(group.conductors.begin(), group.conductors.end());
        std::sort(group.terminals.begin(), group.terminals.end());
        std::sort(group.types.begin(), group.types.end());

        // Unknown extent is deliberately not diagnosed as a conflict. For a
        // known group, every pair must be identical or explicitly bonded by
        // the project's native PotentialTypes configuration.
        if (!group.unknown_extent) {
            for (std::size_t i = 0; i < group.types.size(); ++i) {
                for (std::size_t j = i + 1; j < group.types.size(); ++j) {
                    if (!potentialTypes.isBond(group.types[i], group.types[j])) {
                        group.incompatible_types = true;
                    }
                }
            }
        }
    }

    projection.available = true;
    return projection;
}

} // namespace electrocad
