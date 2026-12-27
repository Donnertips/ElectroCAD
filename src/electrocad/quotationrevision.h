/* SPDX-License-Identifier: GPL-2.0-or-later */
#pragma once

#include "quotationmodel.h"

#include <QDate>
#include <QJsonObject>
#include <QString>

namespace electrocad {

struct QuotationRevision {
    QString organizationId;
    QString quotationId;
    int revision = 1;
    QString status = QStringLiteral("draft"); // draft, sent, approved, rejected
    QString customerName;
    QString customerTaxId;
    QString customerAddress;
    QString customerEmail;
    QDate validUntil;
    QString paymentTerms;
    QString exclusions;
    QString notes;
    Quotation quotation;

    bool isValid(QString *error = nullptr) const;
    QJsonObject toJson() const;
    static bool fromJson(const QJsonObject &json,
                         QuotationRevision *revision,
                         QString *error = nullptr);
};

} // namespace electrocad
