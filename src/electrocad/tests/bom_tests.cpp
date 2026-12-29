/* SPDX-License-Identifier: GPL-2.0-or-later */
#include "bom.h"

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

CircuitAssignment makeAssignment(const QString &id,
                                 double length,
                                 double section,
                                 double rated,
                                 double breaking,
                                 const QString &curve,
                                 const QString &description)
{
    CircuitAssignment a;
    a.circuit_id = id;
    a.load_id = QStringLiteral("L-") + id;
    a.load_description = description;
    a.load.power_w = 1000.0;
    a.cable.length_m = length;
    a.cable.cross_section_mm2 = section;
    a.protection.rated_current_a = rated;
    a.protection.breaking_capacity_ka = breaking;
    a.protection.curve = curve;
    return a;
}

const BomLine *findLine(const QVector<BomLine> &lines, const QString &description)
{
    for (const BomLine &line : lines) {
        if (line.description == description) {
            return &line;
        }
    }
    return nullptr;
}

QVector<CircuitAssignment> csvSample()
{
    QVector<CircuitAssignment> items;
    items.append(makeAssignment(QStringLiteral("C1"), 10.0, 2.5, 16.0, 6.0,
                                QStringLiteral("C"), QStringLiteral("Motor, bomba")));
    items.append(makeAssignment(QStringLiteral("C2"), 10.0, 2.5, 16.0, 6.0,
                                QStringLiteral("C"), QStringLiteral("=cmd")));
    return items;
}

void groupsCablesProtectionsAndLoads()
{
    QVector<CircuitAssignment> items;
    items.append(makeAssignment(QStringLiteral("C1"), 10.0, 2.5, 16.0, 6.0,
                                QStringLiteral("C"), QStringLiteral("Bomba")));
    items.append(makeAssignment(QStringLiteral("C2"), 15.5, 2.5, 16.0, 6.0,
                                QStringLiteral("C"), QStringLiteral("Ventilador")));
    items.append(makeAssignment(QStringLiteral("C3"), 5.0, 4.0, 10.0, 0.0,
                                QString(), QStringLiteral("Luz")));

    const QVector<BomLine> lines = BillOfMaterials::fromAssignments(items);
    CHECK(lines.size() == 7);

    const BomLine *cable = findLine(lines, QStringLiteral("Cabo 2.5 mm²"));
    CHECK(cable != nullptr);
    if (cable) {
        CHECK(qAbs(cable->quantity - 25.5) < 1e-9);
        CHECK(cable->unit == QLatin1String("m"));
        CHECK(cable->circuits == QStringList({QStringLiteral("C1"), QStringLiteral("C2")}));
    }
    const BomLine *thick = findLine(lines, QStringLiteral("Cabo 4 mm²"));
    CHECK(thick != nullptr);
    if (thick) {
        CHECK(qAbs(thick->quantity - 5.0) < 1e-9);
    }

    const BomLine *breaker = findLine(lines, QStringLiteral("Proteção 16 A, 6 kA, curva C"));
    CHECK(breaker != nullptr);
    if (breaker) {
        CHECK(qAbs(breaker->quantity - 2.0) < 1e-9);
        CHECK(breaker->unit == QLatin1String("un"));
    }
    CHECK(findLine(lines, QStringLiteral("Proteção 10 A")) != nullptr);
    CHECK(findLine(lines, QStringLiteral("Bomba, 1000 W")) != nullptr);
}

void skipsCablesWithoutLength()
{
    QVector<CircuitAssignment> items;
    items.append(makeAssignment(QStringLiteral("C1"), 0.0, 2.5, 16.0, 6.0,
                                QStringLiteral("C"), QStringLiteral("Bomba")));
    const QVector<BomLine> lines = BillOfMaterials::fromAssignments(items);
    CHECK(lines.size() == 2);
    for (const BomLine &line : lines) {
        CHECK(line.category != QLatin1String("Cabo"));
    }
}

void csvQuotesAndNeutralisesFormulas()
{
    const QString csv = BillOfMaterials::toCsv(BillOfMaterials::fromAssignments(csvSample()));
    CHECK(csv.startsWith(QStringLiteral("Categoria,Descrição,Quantidade,Unidade,Circuitos\n")));
    CHECK(csv.contains(QStringLiteral("\"Motor, bomba, 1000 W\"")));
    CHECK(csv.contains(QStringLiteral("'=cmd")));
    CHECK(csv.contains(QStringLiteral("Cabo 2.5 mm²,20.00,m,")));

    QVector<BomLine> hostile;
    BomLine formula;
    formula.category = QStringLiteral("Material");
    formula.description = QStringLiteral(" \t=HYPERLINK(\"https://example.invalid\")");
    formula.quantity = 1;
    formula.unit = QStringLiteral("un");
    hostile.append(formula);
    const QString safe = BillOfMaterials::toCsv(hostile);
    CHECK(safe.contains(QStringLiteral("' \t=HYPERLINK")));
    CHECK(safe.contains(QStringLiteral("\"' \t=HYPERLINK")));

}

void semicolonCsvUsesDecimalComma()
{
    const QString csv = BillOfMaterials::toCsv(
        BillOfMaterials::fromAssignments(csvSample()), CsvDelimiter::Semicolon);
    CHECK(csv.startsWith(QStringLiteral("Categoria;Descrição;Quantidade;Unidade;Circuitos\n")));
    CHECK(csv.contains(QStringLiteral("Cabo 2.5 mm²;20,00;m;")));
    CHECK(csv.contains(QStringLiteral("'=cmd")));
}

void utf8BytesHaveOptionalBom()
{
    const QVector<BomLine> lines = BillOfMaterials::fromAssignments(csvSample());

    LabelExportOptions withBom;
    CHECK(BillOfMaterials::toBytes(lines, withBom)
              .startsWith(QByteArray("\xEF\xBB\xBF", 3)));

    LabelExportOptions withoutBom;
    withoutBom.utf8_bom = false;
    const QByteArray plain = BillOfMaterials::toBytes(lines, withoutBom);
    CHECK(!plain.startsWith(QByteArray("\xEF\xBB\xBF", 3)));
    CHECK(plain.startsWith(QByteArray("Categoria,")));

    LabelExportOptions semicolon;
    semicolon.delimiter = CsvDelimiter::Semicolon;
    CHECK(BillOfMaterials::toBytes(lines, semicolon)
              .mid(3).startsWith(QByteArray("Categoria;")));
}

void emptyInputGivesHeaderOnly()
{
    const QVector<BomLine> lines = BillOfMaterials::fromAssignments({});
    CHECK(lines.isEmpty());
    CHECK(BillOfMaterials::toCsv(lines)
          == QStringLiteral("Categoria,Descrição,Quantidade,Unidade,Circuitos\n"));
}

} // namespace

int main()
{
    groupsCablesProtectionsAndLoads();
    skipsCablesWithoutLength();
    csvQuotesAndNeutralisesFormulas();
    semicolonCsvUsesDecimalComma();
    utf8BytesHaveOptionalBom();
    emptyInputGivesHeaderOnly();
    return failures == 0 ? 0 : 1;
}
