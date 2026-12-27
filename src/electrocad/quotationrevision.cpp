/* SPDX-License-Identifier: GPL-2.0-or-later */
#include "quotationrevision.h"

#include <QJsonDocument>

namespace electrocad {
namespace {
bool fail(QString *error, const QString &message)
{
    if (error) *error = message;
    return false;
}
bool validStatus(const QString &status)
{
    return status == QStringLiteral("draft") || status == QStringLiteral("sent")
        || status == QStringLiteral("approved") || status == QStringLiteral("rejected");
}
}

bool QuotationRevision::isValid(QString *error) const
{
    if (organizationId.trimmed().isEmpty() || quotationId.trimmed().isEmpty())
        return fail(error, QStringLiteral("Organization and quotation identifiers are required."));
    if (revision < 1)
        return fail(error, QStringLiteral("Quotation revision must be positive."));
    if (!validStatus(status))
        return fail(error, QStringLiteral("Unsupported quotation status."));
    if (validUntil.isValid() && validUntil < QDate::currentDate())
        return fail(error, QStringLiteral("Quotation validity date cannot be in the past."));
    if (!quotation.isValid(error)) return false;
    if (quotation.id != quotationId)
        return fail(error, QStringLiteral("Quotation revision id does not match its quotation."));
    return true;
}

QJsonObject QuotationRevision::toJson() const
{
    return {
        {QStringLiteral("schema_version"), 1},
        {QStringLiteral("organization_id"), organizationId},
        {QStringLiteral("quotation_id"), quotationId},
        {QStringLiteral("revision"), revision},
        {QStringLiteral("status"), status},
        {QStringLiteral("customer_name"), customerName},
        {QStringLiteral("customer_tax_id"), customerTaxId},
        {QStringLiteral("customer_address"), customerAddress},
        {QStringLiteral("customer_email"), customerEmail},
        {QStringLiteral("valid_until"), validUntil.isValid() ? validUntil.toString(Qt::ISODate) : QString()},
        {QStringLiteral("payment_terms"), paymentTerms},
        {QStringLiteral("exclusions"), exclusions},
        {QStringLiteral("notes"), notes},
        {QStringLiteral("quotation"), quotation.toJson()}
    };
}

bool QuotationRevision::fromJson(const QJsonObject &json,
                                 QuotationRevision *revision,
                                 QString *error)
{
    if (!revision) return fail(error, QStringLiteral("Quotation revision destination is null."));
    if (json.value(QStringLiteral("schema_version")).toInt() != 1)
        return fail(error, QStringLiteral("Unsupported quotation revision schema version."));
    QuotationRevision candidate;
    candidate.organizationId = json.value(QStringLiteral("organization_id")).toString();
    candidate.quotationId = json.value(QStringLiteral("quotation_id")).toString();
    candidate.revision = json.value(QStringLiteral("revision")).toInt(0);
    candidate.status = json.value(QStringLiteral("status")).toString();
    candidate.customerName = json.value(QStringLiteral("customer_name")).toString();
    candidate.customerTaxId = json.value(QStringLiteral("customer_tax_id")).toString();
    candidate.customerAddress = json.value(QStringLiteral("customer_address")).toString();
    candidate.customerEmail = json.value(QStringLiteral("customer_email")).toString();
    const QString date = json.value(QStringLiteral("valid_until")).toString();
    if (!date.isEmpty()) {
        candidate.validUntil = QDate::fromString(date, Qt::ISODate);
        if (!candidate.validUntil.isValid())
            return fail(error, QStringLiteral("Quotation validity date is invalid."));
    }
    candidate.paymentTerms = json.value(QStringLiteral("payment_terms")).toString();
    candidate.exclusions = json.value(QStringLiteral("exclusions")).toString();
    candidate.notes = json.value(QStringLiteral("notes")).toString();
    if (!json.value(QStringLiteral("quotation")).isObject()
        || !Quotation::fromJson(json.value(QStringLiteral("quotation")).toObject(),
                                &candidate.quotation, error)) return false;
    if (!candidate.isValid(error)) return false;
    *revision = candidate;
    return true;
}
} // namespace electrocad
