/* SPDX-License-Identifier: GPL-2.0-or-later */
#include "designreport.h"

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

static CircuitAssignment assignment(const QString &id, const char *loadComponent)
{
    CircuitAssignment value;
    value.circuit_id = id;
    value.protection_id = QStringLiteral("Q1");
    value.protection_terminal = terminal("PROT", "OUT");
    value.load_id = QStringLiteral("M1");
    value.load_description = QStringLiteral("Motor de 5,5 kW");
    value.load_terminal = terminal(loadComponent, "IN");

    value.load.power_w = 5500.0;
    value.load.power_factor = 0.85;
    value.load.efficiency = 0.90;
    value.load.supply = SupplySystem::ThreePhase400;
    value.load.is_motor = true;
    value.load.starting_factor = 6.0;

    value.cable.id = QStringLiteral("C-001");
    value.cable.length_m = 35.0;
    value.cable.method = InstallationMethod::B1;

    value.protection.id = QStringLiteral("Q1");
    value.protection.description = QStringLiteral("Disjuntor motor");
    value.protection.rated_current_a = 16.0;
    return value;
}

int main()
{
    ElectricalModel model;
    const TerminalRef protection = terminal("PROT", "OUT");
    const TerminalRef load = terminal("MOTOR", "IN");
    const TerminalRef orphan = terminal("ORPHAN", "IN");
    model.registerTerminal(protection);
    model.registerTerminal(load);
    model.registerTerminal(orphan);
    model.connect(protection, load);

    QVector<CircuitAssignment> assignments;
    assignments.append(assignment(QStringLiteral("CC-001"), "MOTOR"));
    assignments.append(assignment(QStringLiteral("CC-002"), "ORPHAN"));

    QStringList errors;
    const CircuitCatalog catalog =
        DesignReport::catalogFromAssignments(model, assignments, &errors);

    expect(catalog.entries().size() == 1, "only the connected circuit is reported");
    expect(catalog.contains(QStringLiteral("CC-001")), "connected circuit is in the catalog");
    expect(errors.size() == 1, "the unconnected circuit yields one error");
    expect(!errors.isEmpty() && errors.first().startsWith(QStringLiteral("CC-002")),
           "the error names the failing circuit");

    const CircuitCatalog withoutErrors =
        DesignReport::catalogFromAssignments(model, assignments);
    expect(withoutErrors.entries().size() == 1, "errors pointer is optional");

    const QString csv = DesignReport::catalogToCsv(catalog);
    const QStringList lines = csv.split(QLatin1Char('\n'), Qt::SkipEmptyParts);
    expect(lines.size() == 2, "csv has a header and one row");
    expect(csv.startsWith(QStringLiteral("circuit_id,")), "csv starts with the header");
    expect(csv.contains(QStringLiteral("PRELIMINARY_REVIEW_REQUIRED")),
           "CSV does not present preliminary calculations as certified OK");
    expect(lines.size() == 2 && lines.at(1).startsWith(QStringLiteral("CC-001,M1,C-001,35.0,")),
           "csv row carries circuit, load, cable and length");
    expect(csv.contains(QStringLiteral(",16,13,10.38,")),
           "CSV distinguishes installed 16 A protection from the 13 A theoretical suggestion");

    const QJsonObject reportJson = DesignReport::catalogToJson(catalog);
    const QJsonObject reportProtection = reportJson.value(QStringLiteral("circuits"))
        .toArray().first().toObject().value(QStringLiteral("protection")).toObject();
    expect(reportProtection.value(QStringLiteral("installed_rating_a")).toDouble() == 16.0,
           "JSON report exposes the installed protective device rating");
    expect(reportProtection.value(QStringLiteral("current_coordination_ok")).toBool(),
           "JSON report identifies the basic current coordination result");
    expect(reportJson.value(QStringLiteral("circuits")).toArray().first().toObject()
               .value(QStringLiteral("engineering_status")).toString()
               == QStringLiteral("preliminary_review_required"),
           "JSON report marks engineering review as mandatory");
    expect(!reportProtection.value(QStringLiteral("short_circuit_verified")).toBool(),
           "JSON report does not imply short-circuit verification");

    const QString markdown = DesignReport::catalogToMarkdown(catalog);
    expect(markdown.contains(QStringLiteral("CC-001")), "markdown includes the project circuit");
    expect(markdown.contains(QStringLiteral("Relatório preliminar")),
           "Markdown clearly identifies the report as preliminary");

    const CircuitCatalog empty = DesignReport::catalogFromAssignments(model, {});
    expect(DesignReport::catalogToCsv(empty).split(QLatin1Char('\n'), Qt::SkipEmptyParts).size() == 1,
           "empty project yields only the header");

    if (failures == 0) {
        std::cout << "design report project tests passed\n";
        return 0;
    }

    std::cerr << failures << " design report project test(s) failed\n";
    return 1;
}
