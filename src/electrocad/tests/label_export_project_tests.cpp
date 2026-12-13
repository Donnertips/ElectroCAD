/* SPDX-License-Identifier: GPL-2.0-or-later */
#include "labelexport.h"

#include <iostream>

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
    a.load_id = loadId;
    a.load_description = loadDescription;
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
        if (record.identifier == identifier) {
            return &record;
        }
    }
    return nullptr;
}

void buildsLabelsWithoutDuplicates()
{
    const QVector<LabelRecord> records = LabelExport::fromAssignments(sampleAssignments());
    CHECK(records.size() == 11);

    int protections = 0;
    for (const LabelRecord &record : records) {
        if (record.type == QLatin1String("PROTECTION")) {
            ++protections;
        }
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

    QVector<CircuitAssignment> blank;
    CircuitAssignment a = makeAssignment(QStringLiteral("C9"), QString(), QString(),
                                         QString(), 2.5);
    a.cable.id.clear();
    blank.append(a);
    for (const LabelRecord &record : LabelExport::fromAssignments(blank)) {
        CHECK(!record.identifier.trimmed().isEmpty());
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
    writesCommaCsvWithPortugueseHeader();
    writesSemicolonCsvWithDecimalComma();
    writesUtf8WithOptionalBom();
    neutralisesFormulasAndSkipsEmptyIdentifiers();
    emptyInputGivesHeaderOnly();
    return failures == 0 ? 0 : 1;
}
