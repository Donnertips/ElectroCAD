/* SPDX-License-Identifier: GPL-2.0-or-later */
#include "quotationbomimporter.h"

#include <iostream>
#include <limits>

using namespace electrocad;

namespace {
int failures = 0;
#define CHECK(condition) do { if (!(condition)) { std::cerr << "FAIL line " << __LINE__ << ": " #condition "\n"; ++failures; } } while (false)

Quotation sampleQuotation()
{
    Quotation q;
    q.id = QStringLiteral("Q-BOM-1");
    return q;
}

BomLine sampleBom(double quantity = 2.5)
{
    BomLine line;
    line.category = QStringLiteral("Proteção");
    line.description = QStringLiteral("Disjuntor 16 A, curva C");
    line.quantity = quantity;
    line.unit = QStringLiteral("un");
    line.circuits = {QStringLiteral("C2"), QStringLiteral("C1")};
    return line;
}

void importsTechnicalDataWithoutInventingCommercialData()
{
    Quotation q = sampleQuotation();
    QuotationBomImportResult result;
    CHECK(QuotationBomImporter::synchronize(q, {sampleBom()}, &result));
    CHECK(result.added == 1);
    CHECK(q.lines.size() == 1);
    const QuotationLine &line = q.lines.first();
    CHECK(line.kind == QLatin1String("material"));
    CHECK(line.description == QLatin1String("Disjuntor 16 A, curva C"));
    CHECK(line.unit == QLatin1String("un"));
    CHECK(line.quantityMilliUnits == 2500);
    CHECK(line.sourceBomCategory == QStringLiteral("Proteção"));
    CHECK(line.sourceBomCircuits == QStringList({QStringLiteral("C1"), QStringLiteral("C2")}));
    CHECK(line.reference.isEmpty());
    CHECK(line.manufacturer.isEmpty());
    CHECK(line.costUnitPriceMinor == 0);
    CHECK(line.saleUnitPriceMinor == 0);
}

void reimportIsIdempotentAndPreservesCommercialEdits()
{
    Quotation q = sampleQuotation();
    CHECK(QuotationBomImporter::synchronize(q, {sampleBom()}));
    q.lines[0].reference = QStringLiteral("iC60N-C16");
    q.lines[0].manufacturer = QStringLiteral("Schneider Electric");
    q.lines[0].costUnitPriceMinor = 850;
    q.lines[0].saleUnitPriceMinor = 1250;
    q.lines[0].discountBasisPoints = 500;
    q.lines[0].vatBasisPoints = 2300;
    const QString id = q.lines[0].id;

    QuotationBomImportResult result;
    CHECK(QuotationBomImporter::synchronize(q, {sampleBom()}, &result));
    CHECK(result.unchanged == 1);
    CHECK(result.added == 0 && result.updated == 0);
    CHECK(q.lines.size() == 1);
    CHECK(q.lines[0].id == id);
    CHECK(q.lines[0].reference == QLatin1String("iC60N-C16"));
    CHECK(q.lines[0].manufacturer == QLatin1String("Schneider Electric"));
    CHECK(q.lines[0].costUnitPriceMinor == 850);
    CHECK(q.lines[0].saleUnitPriceMinor == 1250);
    CHECK(q.lines[0].discountBasisPoints == 500);
    CHECK(q.lines[0].vatBasisPoints == 2300);
}

void updatesQuantityAndRetainsManualQuotationLines()
{
    Quotation q = sampleQuotation();
    QuotationLine manual;
    manual.id = QStringLiteral("MANUAL-1");
    manual.kind = QStringLiteral("service");
    manual.description = QStringLiteral("Montagem");
    manual.unit = QStringLiteral("h");
    q.lines.append(manual);
    CHECK(QuotationBomImporter::synchronize(q, {sampleBom()}));
    CHECK(QuotationBomImporter::synchronize(q, {sampleBom(4.0)}));
    CHECK(q.lines.size() == 2);
    CHECK(q.lines[0].id == QLatin1String("MANUAL-1"));
    CHECK(q.lines[1].sourceBomKey.size() == 64);
    CHECK(q.lines[1].quantityMilliUnits == 4000);
}

void circuitMembershipChangesUpdateTheSameImportedLine()
{
    Quotation q = sampleQuotation();
    CHECK(QuotationBomImporter::synchronize(q, {sampleBom()}));
    const QString id = q.lines.first().id;
    BomLine changed = sampleBom();
    changed.circuits = {QStringLiteral("C3")};
    QuotationBomImportResult result;
    CHECK(QuotationBomImporter::synchronize(q, {changed}, &result));
    CHECK(result.updated == 1);
    CHECK(q.lines.size() == 1);
    CHECK(q.lines.first().id == id);
    CHECK(q.lines.first().sourceBomCircuits == QStringList({QStringLiteral("C3")}));
}

void missingBomItemsAreRetainedRatherThanDeleted()
{
    Quotation q = sampleQuotation();
    CHECK(QuotationBomImporter::synchronize(q, {sampleBom()}));
    QuotationBomImportResult result;
    CHECK(QuotationBomImporter::synchronize(q, {}, &result));
    CHECK(q.lines.size() == 1);
    CHECK(result.retainedMissing == 1);
}

void rejectsAmbiguousDuplicateAndInvalidInputTransactionally()
{
    Quotation q = sampleQuotation();
    QuotationLine manual;
    manual.id = QStringLiteral("MANUAL");
    manual.kind = QStringLiteral("service");
    manual.description = QStringLiteral("Serviço");
    manual.unit = QStringLiteral("un");
    q.lines.append(manual);
    const QJsonObject before = q.toJson();

    CHECK(!QuotationBomImporter::synchronize(q, {sampleBom(), sampleBom()}));
    CHECK(q.toJson() == before);

    BomLine invalid = sampleBom();
    invalid.quantity = 0.0;
    CHECK(!QuotationBomImporter::synchronize(q, {invalid}));
    CHECK(q.toJson() == before);
}

void rejectsNonFiniteAndUnrepresentableQuantitiesTransactionally()
{
    Quotation q = sampleQuotation();
    CHECK(QuotationBomImporter::synchronize(q, {sampleBom()}));
    const QJsonObject before = q.toJson();

    const double invalidQuantities[] = {
        std::numeric_limits<double>::quiet_NaN(),
        std::numeric_limits<double>::infinity(),
        -std::numeric_limits<double>::infinity(),
        0.0001,
        std::numeric_limits<double>::max()
    };
    for (double quantity : invalidQuantities) {
        BomLine invalid = sampleBom(quantity);
        CHECK(!QuotationBomImporter::synchronize(q, {invalid}));
        CHECK(q.toJson() == before);
    }
}

void roundTripsBomSourceMetadata()
{
    Quotation q = sampleQuotation();
    CHECK(QuotationBomImporter::synchronize(q, {sampleBom()}));
    Quotation restored;
    CHECK(Quotation::fromJson(q.toJson(), &restored));
    CHECK(restored.lines.first().sourceBomKey == q.lines.first().sourceBomKey);
    CHECK(restored.lines.first().sourceBomCircuits == q.lines.first().sourceBomCircuits);
}
}

int main()
{
    importsTechnicalDataWithoutInventingCommercialData();
    reimportIsIdempotentAndPreservesCommercialEdits();
    updatesQuantityAndRetainsManualQuotationLines();
    circuitMembershipChangesUpdateTheSameImportedLine();
    missingBomItemsAreRetainedRatherThanDeleted();
    rejectsAmbiguousDuplicateAndInvalidInputTransactionally();
    rejectsNonFiniteAndUnrepresentableQuantitiesTransactionally();
    roundTripsBomSourceMetadata();
    return failures == 0 ? 0 : 1;
}
