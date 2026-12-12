/* SPDX-License-Identifier: GPL-2.0-or-later */
#include "circuitcatalog.h"
#include "designreport.h"
#include "identificationservice.h"
#include "labelcatalog.h"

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

static CircuitDesign motorDesign()
{
    CircuitDesign design;
    design.load.id = QStringLiteral("M1");
    design.load.description = QStringLiteral("Motor de 5,5 kW");
    design.load.power_w = 5500.0;
    design.load.power_factor = 0.85;
    design.load.efficiency = 0.90;
    design.load.supply = SupplySystem::ThreePhase400;
    design.load.is_motor = true;
    design.load.starting_factor = 6.0;

    design.cable.id = QStringLiteral("C-001");
    design.cable.from_id = QStringLiteral("Q1");
    design.cable.to_id = QStringLiteral("M1");
    design.cable.length_m = 35.0;
    design.cable.method = InstallationMethod::B1;

    design.protection.id = QStringLiteral("Q1");
    design.protection.description = QStringLiteral("Disjuntor motor");
    design.protection.rated_current_a = 16.0;
    return design;
}

int main()
{
    IdentificationService identifiers;
    identifiers.setPrefix(QStringLiteral("circuit"), QStringLiteral("CC"));

    CircuitCatalog catalog;
    const QString firstId = catalog.addGenerated(QStringLiteral("circuit"), motorDesign(), identifiers);
    const QString secondId = catalog.addGenerated(QStringLiteral("circuit"), motorDesign(), identifiers);

    expect(firstId == QStringLiteral("CC-001"), "first generated circuit id");
    expect(secondId == QStringLiteral("CC-002"), "second generated circuit id");
    expect(catalog.entries().size() == 2, "two generated circuits stored");

    const CircuitEntry *entry = catalog.entry(firstId);
    expect(entry != nullptr, "generated circuit is retrievable");
    expect(entry->result.suggested_cross_section_mm2 >= 2.5, "generated circuit is sized");

    const QVector<LabelRecord> labels = LabelCatalog::fromCircuit(entry->design, entry->result);
    expect(labels.size() == 7, "three-phase circuit creates seven labels");

    const QString csv = LabelCatalog::toCsv(labels);
    expect(csv.contains(QStringLiteral("\"CC-001\"")) == false, "catalog id is not used as component label");
    expect(csv.contains(QStringLiteral("\"C-001.1\"")), "conductor label is present");

    const QJsonObject reportJson = DesignReport::catalogToJson(catalog);
    const QString reportText = DesignReport::toJsonText(reportJson);
    expect(reportText.contains(QStringLiteral("CC-001")), "JSON report includes first circuit");
    expect(reportText.contains(QStringLiteral("CC-002")), "JSON report includes second circuit");
    expect(reportText.contains(QStringLiteral("design_current_a")), "JSON report includes sizing result");

    ElectricalModel connectedModel;
    const TerminalRef protectionTerminal{"Q1", "OUT"};
    const TerminalRef loadTerminal{"M1", "IN"};
    expect(connectedModel.registerTerminal(protectionTerminal), "report model registers protection terminal");
    expect(connectedModel.registerTerminal(loadTerminal), "report model registers load terminal");
    expect(connectedModel.connect(protectionTerminal, loadTerminal) == ConnectionError::None,
           "report model connects protection and load");

    CircuitAssignment assignment;
    assignment.circuit_id = QStringLiteral("CC-REPORT-001");
    assignment.protection_id = QStringLiteral("Q1");
    assignment.protection_terminal = protectionTerminal;
    assignment.load_id = QStringLiteral("M1");
    assignment.load_description = QStringLiteral("Motor 5,5 kW");
    assignment.load_terminal = loadTerminal;
    assignment.load.id = assignment.load_id;
    assignment.load.description = assignment.load_description;
    assignment.load.power_w = 5500.0;
    assignment.load.power_factor = 0.85;
    assignment.load.efficiency = 0.90;
    assignment.load.supply = SupplySystem::ThreePhase400;
    assignment.load.is_motor = true;
    assignment.load.starting_factor = 6.0;
    assignment.cable.id = QStringLiteral("C-REPORT-001");
    assignment.cable.from_id = assignment.protection_id;
    assignment.cable.to_id = assignment.load_id;
    assignment.cable.length_m = 20.0;
    assignment.cable.cross_section_mm2 = 2.5;
    assignment.cable.min_cross_section_mm2 = 2.5;
    assignment.cable.grouped_circuits = 1;
    assignment.protection.id = assignment.protection_id;
    assignment.protection.rated_current_a = 16.0;
    assignment.protection.breaking_capacity_ka = 6.0;

    CircuitAssignment invalidAssignment = assignment;
    invalidAssignment.circuit_id = QStringLiteral("CC-REPORT-INVALID");
    invalidAssignment.load_terminal = {"missing-component", "missing-terminal"};
    QStringList assignmentErrors;
    const CircuitCatalog assignmentCatalog = DesignReport::catalogFromAssignments(
        connectedModel, {assignment, invalidAssignment}, &assignmentErrors);
    expect(assignmentCatalog.entries().size() == 1,
           "report catalog includes only assignments connected to the diagram");
    expect(assignmentErrors.size() == 1,
           "report catalog explains why invalid assignments were skipped");
    const QString assignmentCsv = DesignReport::catalogToCsv(assignmentCatalog);
    expect(assignmentCsv.contains(QStringLiteral("CC-REPORT-001")),
           "assignment report CSV contains valid circuit");
    expect(!assignmentCsv.contains(QStringLiteral("CC-REPORT-INVALID")),
           "assignment report CSV excludes invalid circuit");
    expect(DesignReport::catalogToMarkdown(assignmentCatalog)
               .contains(QStringLiteral("CC-REPORT-001")),
           "assignment report Markdown contains valid circuit");
    expect(DesignReport::catalogToJson(assignmentCatalog)
               .value(QStringLiteral("circuits")).toArray().size() == 1,
           "assignment report JSON contains one valid circuit");

    const QString markdown = DesignReport::catalogToMarkdown(catalog);
    expect(markdown.contains(QStringLiteral("# Relatório de dimensionamento")), "Markdown report header");
    expect(markdown.contains(QStringLiteral("# Circuito CC-001")), "Markdown circuit section");
    expect(markdown.contains(QStringLiteral("Secção mínima calculada")), "Markdown sizing result");

    if (failures == 0) {
        std::cout << "design integration tests passed\n";
        return 0;
    }

    std::cerr << failures << " design integration test(s) failed\n";
    return 1;
}
