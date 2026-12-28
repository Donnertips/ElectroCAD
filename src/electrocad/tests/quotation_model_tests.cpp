/* SPDX-License-Identifier: GPL-2.0-or-later */
#include "quotationmodel.h"

#include <QJsonDocument>
#include <iostream>
#include <limits>

using namespace electrocad;

namespace {
int failures = 0;
#define CHECK(condition) do { if (!(condition)) { std::cerr << "FAIL line " << __LINE__ << ": " #condition "\n"; ++failures; } } while (false)

Quotation sample()
{
    Quotation q;
    q.id = QStringLiteral("Q-2026-001");
    q.discountBasisPoints = 500;
    QuotationLine material;
    material.id = QStringLiteral("L1");
    material.kind = QStringLiteral("material");
    material.reference = QStringLiteral("LC1D12");
    material.description = QStringLiteral("Contactor");
    material.manufacturer = QStringLiteral("Schneider Electric");
    material.unit = QStringLiteral("un");
    material.quantityMilliUnits = 2000;
    material.costUnitPriceMinor = 1000;
    material.saleUnitPriceMinor = 2000;
    material.discountBasisPoints = 1000;
    material.vatBasisPoints = 2300;
    q.lines.append(material);

    QuotationLine travel;
    travel.id = QStringLiteral("L2");
    travel.kind = QStringLiteral("travel");
    travel.description = QStringLiteral("Deslocação");
    travel.unit = QStringLiteral("serviço");
    travel.quantityMilliUnits = 1000;
    travel.costUnitPriceMinor = 500;
    travel.saleUnitPriceMinor = 1000;
    travel.vatBasisPoints = 600;
    q.lines.append(travel);
    return q;
}

void calculatesCostDiscountAndMixedVat()
{
    const Quotation q = sample();
    QuotationTotals totals;
    CHECK(q.calculate(&totals));
    CHECK(totals.costSubtotalMinor == 2500);
    CHECK(totals.salesSubtotalBeforeQuoteDiscountMinor == 5000);
    CHECK(totals.lineDiscountMinor == 400);
    CHECK(totals.quoteDiscountMinor == 230);
    CHECK(totals.netSubtotalMinor == 4370);
    CHECK(totals.vatTotalMinor == 844);
    CHECK(totals.vatBreakdown.size() == 2);
    CHECK(totals.vatBreakdown.at(0).vatBasisPoints == 600);
    CHECK(totals.vatBreakdown.at(0).taxableMinor == 950);
    CHECK(totals.vatBreakdown.at(0).vatMinor == 57);
    CHECK(totals.vatBreakdown.at(1).vatBasisPoints == 2300);
    CHECK(totals.vatBreakdown.at(1).taxableMinor == 3420);
    CHECK(totals.vatBreakdown.at(1).vatMinor == 787);
    CHECK(totals.grandTotalMinor == 5214);
    CHECK(totals.grossMarginMinor == 1870);
}

void roundTripsJson()
{
    const Quotation original = sample();
    Quotation restored;
    CHECK(Quotation::fromJson(original.toJson(), &restored));
    CHECK(restored.id == original.id);
    CHECK(restored.lines.size() == 2);
    CHECK(restored.lines.at(0).reference == QStringLiteral("LC1D12"));
    CHECK(restored.lines.at(0).quantityMilliUnits == 2000);
    CHECK(restored.toJson() == original.toJson());
}

void rejectsInvalidData()
{
    Quotation q = sample();
    q.lines[1].id = q.lines[0].id;
    CHECK(!q.isValid());

    q = sample();
    q.lines[0].discountBasisPoints = 10001;
    CHECK(!q.isValid());

    q = sample();
    q.currencyCode = QStringLiteral("eur");
    CHECK(!q.isValid());

    QJsonObject corrupt = sample().toJson();
    corrupt.insert(QStringLiteral("schema_version"), 99);
    Quotation restored;
    CHECK(!Quotation::fromJson(corrupt, &restored));
}


void allocatesGlobalDiscountExactlyAcrossVatRates()
{
    Quotation q;
    q.id = QStringLiteral("Q-allocation");
    q.discountBasisPoints = 5000;
    QuotationLine highVat;
    highVat.id = QStringLiteral("L1");
    highVat.kind = QStringLiteral("material");
    highVat.description = QStringLiteral("Linha com IVA elevado");
    highVat.unit = QStringLiteral("un");
    highVat.saleUnitPriceMinor = 3;
    highVat.costUnitPriceMinor = 0;
    highVat.vatBasisPoints = 10000;
    q.lines.append(highVat);

    QuotationLine zeroVat;
    zeroVat.id = QStringLiteral("L2");
    zeroVat.kind = QStringLiteral("service");
    zeroVat.description = QStringLiteral("Linha sem IVA");
    zeroVat.unit = QStringLiteral("un");
    zeroVat.saleUnitPriceMinor = 4;
    zeroVat.costUnitPriceMinor = 0;
    zeroVat.vatBasisPoints = 0;
    q.lines.append(zeroVat);

    QuotationTotals totals;
    CHECK(q.calculate(&totals));
    CHECK(totals.quoteDiscountMinor == 4);
    CHECK(totals.netSubtotalMinor == 3);
    CHECK(totals.vatTotalMinor == 2);
    CHECK(totals.vatBreakdown.size() == 2);
    CHECK(totals.vatBreakdown.at(0).vatBasisPoints == 0);
    CHECK(totals.vatBreakdown.at(0).taxableMinor == 1);
    CHECK(totals.vatBreakdown.at(0).vatMinor == 0);
    CHECK(totals.vatBreakdown.at(1).vatBasisPoints == 10000);
    CHECK(totals.vatBreakdown.at(1).taxableMinor == 2);
    CHECK(totals.vatBreakdown.at(1).vatMinor == 2);
    CHECK(totals.grandTotalMinor == 5);
}

void usesExactHalfUpRoundingAndRejectsOverflow()
{
    Quotation q;
    q.id = QStringLiteral("Q-rounding");
    QuotationLine halfCent;
    halfCent.id = QStringLiteral("L-half");
    halfCent.kind = QStringLiteral("service");
    halfCent.description = QStringLiteral("Arredondamento");
    halfCent.unit = QStringLiteral("un");
    halfCent.quantityMilliUnits = 1;
    halfCent.costUnitPriceMinor = 0;
    halfCent.saleUnitPriceMinor = 500;
    halfCent.vatBasisPoints = 5000;
    q.lines.append(halfCent);

    QuotationTotals totals;
    CHECK(q.calculate(&totals));
    CHECK(totals.salesSubtotalBeforeQuoteDiscountMinor == 1);
    CHECK(totals.vatTotalMinor == 1);
    CHECK(totals.grandTotalMinor == 2);

    q.lines[0].quantityMilliUnits = std::numeric_limits<qint64>::max();
    q.lines[0].saleUnitPriceMinor = 1001;
    CHECK(!q.calculate(&totals));
}

void preservesLargeIntegerValues()
{
    Quotation q = sample();
    q.lines[0].quantityMilliUnits = 9007199254740993LL;
    q.lines[0].costUnitPriceMinor = 0;
    q.lines[0].saleUnitPriceMinor = 0;
    Quotation restored;
    CHECK(Quotation::fromJson(q.toJson(), &restored));
    CHECK(restored.lines.at(0).quantityMilliUnits == 9007199254740993LL);
}

void emptyQuotationHasZeroTotals()
{
    Quotation q;
    q.id = QStringLiteral("Q-empty");
    QuotationTotals totals;
    CHECK(q.calculate(&totals));
    CHECK(totals.grandTotalMinor == 0);
    CHECK(totals.grossMarginMinor == 0);
}
}

int main()
{
    calculatesCostDiscountAndMixedVat();
    roundTripsJson();
    rejectsInvalidData();
    allocatesGlobalDiscountExactlyAcrossVatRates();
    usesExactHalfUpRoundingAndRejectsOverflow();
    preservesLargeIntegerValues();
    emptyQuotationHasZeroTotals();
    return failures == 0 ? 0 : 1;
}
