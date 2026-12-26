/* SPDX-License-Identifier: GPL-2.0-or-later */
#include "labelexport.h"
#include "circuitassignmentstore.h"

#include <QJsonArray>
#include <QJsonObject>

#include <cmath>
#include <iostream>
#include <limits>

using namespace electrocad;

namespace {

int failures = 0;

#define CHECK(condition)                                                        \
    do {                                                                        \
        if (!(condition)) {                                                     \
            std::cerr << "FAIL line " << __LINE__ << ": " #condition << "\n";  \
            ++failures;                                                         \
        }                                                                       \
    } while (false)

CircuitAssignment makeAssignment(const QString &circuit,
                                 const QString &protectionId,
                                 const QString &loadId,
                                 const QString &loadDescription,
                                 double section)
{
    CircuitAssignment a;
    a.circuit_id = circuit;
    a.protection_id = protectionId;
    a.protection_terminal = {protectionId.toStdString(), "2"};
    a.load_id = loadId;
    a.load_description = loadDescription;
    a.load_terminal = {loadId.toStdString(), "1"};
    a.load.id = loadId;
    a.load.description = loadDescription;
    a.load.power_w = 1000.0;
    a.cable.id = QStringLiteral("CABO-") + circuit;
    a.cable.length_m = 10.0;
    a.cable.cross_section_mm2 = section;
    a.protection.id = protectionId;
    a.protection.rated_current_a = 16.0;
    return a;
}

QVector<CircuitAssignment> sampleAssignments()
{
    QVector<CircuitAssignment> items;
    items.append(makeAssignment(QStringLiteral("C1"), QStringLiteral("Q1"),
                                QStringLiteral("M1"), QStringLiteral("Motor, bomba"), 2.5));
    items.append(makeAssignment(QStringLiteral("C2"), QStringLiteral("Q1"),
                                QStringLiteral("M2"), QStringLiteral("Ventilador"), 4.0));
    return items;
}

const LabelRecord *findRecord(const QVector<LabelRecord> &records, const QString &identifier)
{
    for (const LabelRecord &record : records) {
        if (record.identifier == identifier) return &record;
    }
    return nullptr;
}

QVector<LabelRecord> conductorRecords(const CircuitAssignment &assignment)
{
    QStringList errors;
    const QVector<LabelRecord> records =
        LabelExport::fromAssignments({assignment}, &errors);
    CHECK(errors.isEmpty());
    QVector<LabelRecord> conductors;
    for (const LabelRecord &record : records) {
        if (record.type == QLatin1String("CONDUCTOR")) conductors.append(record);
    }
    return conductors;
}

void buildsLabelsWithoutDuplicates()
{
    const QVector<LabelRecord> records = LabelExport::fromAssignments(sampleAssignments());
    CHECK(records.size() == 11);

    int protections = 0;
    for (const LabelRecord &record : records) {
        if (record.type == QLatin1String("PROTECTION")) ++protections;
    }
    CHECK(protections == 1);

    const LabelRecord *cable1 = findRecord(records, QStringLiteral("CABO-C1"));
    const LabelRecord *cable2 = findRecord(records, QStringLiteral("CABO-C2"));
    CHECK(cable1 != nullptr);
    CHECK(cable2 != nullptr);
    if (cable1 && cable2) {
        CHECK(cable1->cross_section == QLatin1String("2.5"));
        CHECK(cable2->cross_section == QLatin1String("4.0"));
    }

    const LabelRecord *conductor = findRecord(records, QStringLiteral("CABO-C1.1"));
    CHECK(conductor != nullptr);
    if (conductor) {
        CHECK(LabelExport::labelText(*conductor) == QLatin1String("CABO-C1.1 Q1->M1"));
        CHECK(conductor->cross_section == QLatin1String("2.5"));
        CHECK(conductor->function == QLatin1String("Fase L"));
    }
    const LabelRecord *pe = findRecord(records, QStringLiteral("CABO-C1.3"));
    CHECK(pe != nullptr);
    if (pe) CHECK(pe->function == QStringLiteral("Proteção PE"));
}

void exportsCorrectPhaseNeutralAndPeSets()
{
    CircuitAssignment single = makeAssignment(
        QStringLiteral("S1"), QStringLiteral("Q2"), QStringLiteral("L1"),
        QStringLiteral("Carga monofásica"), 2.5);
    const QVector<LabelRecord> singleConductors = conductorRecords(single);
    CHECK(singleConductors.size() == 3);
    if (singleConductors.size() == 3) {
        CHECK(singleConductors.at(0).function == QLatin1String("Fase L"));
        CHECK(singleConductors.at(1).function == QLatin1String("Neutro N"));
        CHECK(singleConductors.at(2).function == QStringLiteral("Proteção PE"));
    }

    CircuitAssignment three = makeAssignment(
        QStringLiteral("T1"), QStringLiteral("Q3"), QStringLiteral("M3"),
        QStringLiteral("Motor trifásico"), 2.5);
    three.load.supply = SupplySystem::ThreePhase400;
    three.load.is_motor = true;
    const QVector<LabelRecord> threeConductors = conductorRecords(three);
    CHECK(threeConductors.size() == 4);
    if (threeConductors.size() == 4) {
        CHECK(threeConductors.at(0).function == QLatin1String("Fase L1"));
        CHECK(threeConductors.at(1).function == QLatin1String("Fase L2"));
        CHECK(threeConductors.at(2).function == QLatin1String("Fase L3"));
        CHECK(threeConductors.at(3).function == QStringLiteral("Proteção PE"));
    }

    three.circuit_id = QStringLiteral("T2");
    three.cable.id = QStringLiteral("CABO-T2");
    three.load.id = three.load_id;
    three.load.neutral_required = true;
    const QVector<LabelRecord> threeWithNeutral = conductorRecords(three);
    CHECK(threeWithNeutral.size() == 5);
    if (threeWithNeutral.size() == 5) {
        CHECK(threeWithNeutral.at(3).function == QLatin1String("Neutro N"));
        CHECK(threeWithNeutral.at(4).function == QStringLiteral("Proteção PE"));
    }
}

void writesCommaCsvWithPortugueseHeader()
{
    const QString csv = LabelExport::toCsv(LabelExport::fromAssignments(sampleAssignments()));
    CHECK(csv.startsWith(QStringLiteral(
        "Tipo,Identificador,Texto da etiqueta,Descrição,Origem,Destino,Cabo,Condutor,"
        "Secção (mm²),Função,Tensão,Quantidade\r\n")));
    CHECK(csv.contains(QStringLiteral("CABO-C1.1")));
    CHECK(csv.contains(QStringLiteral("\"Motor, bomba\"")));
    CHECK(csv.count(QStringLiteral("\r\n")) == 12);
}

void writesSemicolonCsvWithDecimalComma()
{
    const QString csv = LabelExport::toCsv(
        LabelExport::fromAssignments(sampleAssignments()), CsvDelimiter::Semicolon);
    CHECK(csv.startsWith(QStringLiteral("Tipo;Identificador;Texto da etiqueta;")));
    CHECK(csv.contains(QStringLiteral(";2,5;")));
    CHECK(csv.contains(QStringLiteral("Motor, bomba")));
    CHECK(!csv.contains(QStringLiteral("\"Motor, bomba\"")));
}

void writesUtf8WithOptionalBom()
{
    const QVector<LabelRecord> records = LabelExport::fromAssignments(sampleAssignments());
    LabelExportOptions withBom;
    const QByteArray bomBytes = LabelExport::toBytes(records, withBom);
    CHECK(bomBytes.startsWith(QByteArray("\xEF\xBB\xBF", 3)));

    LabelExportOptions withoutBom;
    withoutBom.utf8_bom = false;
    const QByteArray plainBytes = LabelExport::toBytes(records, withoutBom);
    CHECK(!plainBytes.startsWith(QByteArray("\xEF\xBB\xBF", 3)));
    CHECK(plainBytes.startsWith(QByteArray("Tipo,")));
}

void neutralisesFormulasAndSkipsEmptyIdentifiers()
{
    QVector<CircuitAssignment> items;
    items.append(makeAssignment(QStringLiteral("C1"), QStringLiteral("=X"),
                                QStringLiteral("M1"), QStringLiteral("Carga"), 2.5));
    const QString csv = LabelExport::toCsv(LabelExport::fromAssignments(items));
    CHECK(csv.contains(QStringLiteral("'=X")));

    LabelRecord dangerous;
    dangerous.type = QStringLiteral("LOAD");
    dangerous.identifier = QStringLiteral("L1");
    dangerous.description = QStringLiteral(" \t=HYPERLINK(\"https://bad\")");
    const QString dangerousCsv = LabelExport::toCsv({dangerous});
    CHECK(dangerousCsv.contains(QStringLiteral("' \t=HYPERLINK")));

    dangerous.description = QStringLiteral("\n+SUM(1,1)");
    const QString newlineCsv = LabelExport::toCsv({dangerous});
    CHECK(newlineCsv.contains(QStringLiteral("'\n+SUM")));

    QVector<CircuitAssignment> blank;
    CircuitAssignment a = makeAssignment(QStringLiteral("C9"), QString(), QString(),
                                         QString(), 2.5);
    a.cable.id.clear();
    blank.append(a);
    QStringList errors;
    for (const LabelRecord &record : LabelExport::fromAssignments(blank, &errors)) {
        CHECK(!record.identifier.trimmed().isEmpty());
    }
}

void rejectsInvalidAssignmentsAndNonFiniteValues()
{
    CircuitAssignment invalid = makeAssignment(
        QStringLiteral("BAD"), QStringLiteral("Q9"), QStringLiteral("M9"),
        QStringLiteral("Inválido"), 2.5);
    invalid.protection_terminal.terminal_id.clear();
    invalid.load.power_w = std::numeric_limits<double>::quiet_NaN();

    QStringList errors;
    const QVector<LabelRecord> records = LabelExport::fromAssignments({invalid}, &errors);
    CHECK(records.isEmpty());
    CHECK(!errors.isEmpty());
}

void persistsExplicitThreePhaseNeutralSelection()
{
    CircuitAssignment assignment = makeAssignment(
        QStringLiteral("T3"), QStringLiteral("Q4"), QStringLiteral("M4"),
        QStringLiteral("Motor trifásico com neutro"), 4.0);
    assignment.load.supply = SupplySystem::ThreePhase400;
    assignment.load.neutral_required = true;

    bool ok = false;
    const QVector<CircuitAssignment> restored = CircuitAssignmentStore::fromJson(
        CircuitAssignmentStore::toJson({assignment}), &ok);
    CHECK(ok);
    CHECK(restored.size() == 1);
    if (restored.size() == 1) {
        CHECK(restored.first().load.neutral_required);
        CHECK(restored.first().load.supply == SupplySystem::ThreePhase400);
    }

    QJsonObject legacyDocument = CircuitAssignmentStore::toJson({assignment});
    QJsonArray legacyItems = legacyDocument.value(QStringLiteral("assignments")).toArray();
    QJsonObject legacyItem = legacyItems.first().toObject();
    QJsonObject legacyLoad = legacyItem.value(QStringLiteral("load")).toObject();
    legacyLoad.remove(QStringLiteral("neutral_required"));
    legacyItem.insert(QStringLiteral("load"), legacyLoad);
    legacyItems.replace(0, legacyItem);
    legacyDocument.insert(QStringLiteral("assignments"), legacyItems);

    bool legacyOk = false;
    const QVector<CircuitAssignment> legacyRestored =
        CircuitAssignmentStore::fromJson(legacyDocument, &legacyOk);
    CHECK(legacyOk);
    CHECK(legacyRestored.size() == 1);
    if (legacyRestored.size() == 1) {
        CHECK(!legacyRestored.first().load.neutral_required);
    }
}

void emptyInputGivesHeaderOnly()
{
    const QVector<LabelRecord> records = LabelExport::fromAssignments({});
    CHECK(records.isEmpty());
    CHECK(LabelExport::toCsv(records).count(QStringLiteral("\r\n")) == 1);
}

} // namespace

int main()
{
    buildsLabelsWithoutDuplicates();
    exportsCorrectPhaseNeutralAndPeSets();
    writesCommaCsvWithPortugueseHeader();
    writesSemicolonCsvWithDecimalComma();
    writesUtf8WithOptionalBom();
    neutralisesFormulasAndSkipsEmptyIdentifiers();
    rejectsInvalidAssignmentsAndNonFiniteValues();
    persistsExplicitThreePhaseNeutralSelection();
    emptyInputGivesHeaderOnly();
    return failures == 0 ? 0 : 1;
}
