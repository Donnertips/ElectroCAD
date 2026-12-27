/* SPDX-License-Identifier: GPL-2.0-or-later */
#pragma once

#include "bom.h"
#include "quotationmodel.h"

namespace electrocad {

struct QuotationBomImportResult {
    int added = 0;
    int updated = 0;
    int unchanged = 0;
    int retainedMissing = 0;
};

class QuotationBomImporter final {
public:
    // Synchronizes BOM-owned lines only. Commercial fields (references,
    // manufacturer, cost/sale prices, discounts and VAT) are preserved.
    // Previously imported lines absent from the current BOM are retained so
    // an incomplete/filtered BOM cannot silently delete quoted materials.
    static bool synchronize(Quotation &quotation,
                            const QVector<BomLine> &bomLines,
                            QuotationBomImportResult *result = nullptr,
                            QString *error = nullptr);
};

} // namespace electrocad
