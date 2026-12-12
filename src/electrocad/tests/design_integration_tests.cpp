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

    const QString markdown = DesignReport::catalogToMarkdown(catalog);
    expect(markdown.contains(QStringLiteral("# Relatório preliminar de dimensionamento")), "Markdown report header");
    expect(markdown.contains(QStringLiteral("# Circuito CC-001")), "Markdown circuit section");
    expect(markdown.contains(QStringLiteral("Secção mínima calculada")), "Markdown sizing result");

    if (failures == 0) {
        std::cout << "design integration tests passed\n";
        return 0;
    }

    std::cerr << failures << " design integration test(s) failed\n";
    return 1;
}
