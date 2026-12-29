/* SPDX-License-Identifier: GPL-2.0-or-later */
#include "circuitassignmentblock.h"

#include <iostream>

using namespace electrocad;

static int failures = 0;

static void expect(bool condition, const char *message)
{
    if (!condition) {
        std::cerr << "FAIL: " << message << '\n';
        ++failures;
    }
}

static TerminalRef terminal(const char *component, const char *pin)
{
    TerminalRef reference;
    reference.component_id = component;
    reference.terminal_id = pin;
    return reference;
}

static CircuitAssignment assignment(const QString &id, double power)
{
    CircuitAssignment value;
    value.circuit_id = id;
    value.protection_id = QStringLiteral("Q1");
    value.protection_terminal = terminal("PROT", "OUT");
    value.load_id = QStringLiteral("M1");
    value.load_description = QStringLiteral("Motor de 5,5 kW");
    value.load_terminal = terminal("MOTOR", "IN");
    value.load.power_w = power;
    value.load.power_factor = 0.85;
    value.load.efficiency = 0.90;
    value.load.supply = SupplySystem::ThreePhase400;
    value.cable.id = QStringLiteral("C-001");
    value.cable.length_m = 35.0;
    value.protection.id = QStringLiteral("Q1");
    value.protection.rated_current_a = 16.0;
    return value;
}

int main()
{
    const QString modelBlock = QStringLiteral("<electrocad-model>{}</electrocad-model>");
    const QString otherBlock = QStringLiteral("<other-tool data=\\"1\\"/>");

    QVector<CircuitAssignment> assignments;
    assignments.append(assignment(QStringLiteral("CC-001"), 5500.0));
    assignments.append(assignment(QStringLiteral("CC-002"), 7500.0));

    const QString block = CircuitAssignmentBlock::toBlock(assignments);
    expect(CircuitAssignmentBlock::isBlock(block), "serialized block is recognised");
    expect(!CircuitAssignmentBlock::isBlock(modelBlock), "model block is not a circuits block");
    expect(!CircuitAssignmentBlock::isBlock(otherBlock), "foreign block is not a circuits block");

    QVector<CircuitAssignment> restored;
    expect(CircuitAssignmentBlock::restore({block}, &restored)
               == CircuitAssignmentBlock::Status::Restored,
           "block round-trips");
    expect(restored.size() == 2, "both assignments are restored");
    expect(restored.size() == 2 && restored.at(1).circuit_id == QStringLiteral("CC-002")
               && restored.at(1).load.power_w == 7500.0,
           "restored assignment keeps its values");

    expect(CircuitAssignmentBlock::restore({modelBlock, otherBlock}, &restored)
               == CircuitAssignmentBlock::Status::NotFound,
           "missing block is reported as not found");
    expect(CircuitAssignmentBlock::restore({}, nullptr)
               == CircuitAssignmentBlock::Status::NotFound,
           "no blocks at all is not found");

    const QString corrupt = QStringLiteral("<electrocad-circuits>not json</electrocad-circuits>");
    expect(CircuitAssignmentBlock::restore({corrupt}, &restored)
               == CircuitAssignmentBlock::Status::Invalid,
           "unreadable block is invalid, not missing");

    const QStringList duplicateBlocks{block, block};
    const QVector<CircuitAssignment> beforeDuplicateCheck = restored;
    expect(CircuitAssignmentBlock::restore(duplicateBlocks, &restored)
               == CircuitAssignmentBlock::Status::Invalid,
           "duplicate circuits blocks are rejected");
    expect(restored.size() == beforeDuplicateCheck.size()
               && restored.first().circuit_id == beforeDuplicateCheck.first().circuit_id,
           "duplicate block rejection does not partially overwrite restored data");
    expect(CircuitAssignmentBlock::restore({block, corrupt}, nullptr)
               == CircuitAssignmentBlock::Status::Invalid,
           "a valid block followed by a corrupt duplicate is rejected");

    const QVector<CircuitAssignment> beforeMalformed = restored;
    const QString trailingText = block + QStringLiteral(" trailing");
    expect(CircuitAssignmentBlock::restore({trailingText}, &restored)
               == CircuitAssignmentBlock::Status::Invalid,
           "trailing non-XML content is rejected");
    expect(restored.size() == beforeMalformed.size()
               && restored.first().circuit_id == beforeMalformed.first().circuit_id,
           "trailing content rejection leaves restored data unchanged");

    const QString secondRoot = block + QStringLiteral("<vendor-extension/>");
    expect(CircuitAssignmentBlock::restore({secondRoot}, nullptr)
               == CircuitAssignmentBlock::Status::Invalid,
           "a second XML root is rejected");

    QStringList stored = CircuitAssignmentBlock::replace({modelBlock, otherBlock}, assignments);
    expect(stored.size() == 3, "replace appends one circuits block");
    expect(stored.contains(modelBlock) && stored.contains(otherBlock),
           "replace preserves blocks owned by others");

    QVector<CircuitAssignment> single;
    single.append(assignment(QStringLiteral("CC-009"), 3000.0));
    stored = CircuitAssignmentBlock::replace(stored, single);
    expect(stored.size() == 3, "replacing twice leaves a single circuits block");
    expect(CircuitAssignmentBlock::restore(stored, &restored)
                   == CircuitAssignmentBlock::Status::Restored
               && restored.size() == 1
               && restored.first().circuit_id == QStringLiteral("CC-009"),
           "the newest assignments win");

    stored = CircuitAssignmentBlock::replace(stored, {});
    expect(stored.size() == 2, "empty assignments remove the circuits block");
    expect(stored.contains(modelBlock) && stored.contains(otherBlock),
           "removal keeps the other blocks");

    if (failures == 0) {
        std::cout << "circuit assignment block tests passed\n";
        return 0;
    }

    std::cerr << failures << " circuit assignment block test(s) failed\n";
    return 1;
}
