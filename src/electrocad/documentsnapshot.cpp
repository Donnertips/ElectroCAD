/* SPDX-License-Identifier: GPL-2.0-or-later */
#include "documentsnapshot.h"

namespace electrocad {
namespace {

bool fail(QString *error, const QString &message)
{
    if (error) {
        *error = message;
    }
    return false;
}

bool supportedType(const QString &type)
{
    return type == QLatin1String("quotation")
        || type == QLatin1String("electrical_schematic")
        || type == QLatin1String("project_cover")
        || type == QLatin1String("bill_of_materials")
        || type == QLatin1String("technical_report")
        || type == QLatin1String("panel_layout");
}

} // namespace

bool DocumentSnapshot::isValid(QString *error) const
{
    if (documentId.trimmed().isEmpty() || organizationId.trimmed().isEmpty()) {
        return fail(error, QStringLiteral("Document and organization identifiers are required."));
    }
    if (!supportedType(documentType)) {
        return fail(error, QStringLiteral("Unsupported document type."));
    }
    if (templateId.trimmed().isEmpty() || templateRevision < 1) {
        return fail(error, QStringLiteral("A valid template identifier and revision are required."));
    }
    if (createdAtUtc.trimmed().isEmpty()) {
        return fail(error, QStringLiteral("Snapshot creation timestamp is required."));
    }
    if (companyProfile.isEmpty() || templateProfile.isEmpty() || content.isEmpty()) {
        return fail(error, QStringLiteral("Company, template and document content snapshots are required."));
    }
    return true;
}

QJsonObject DocumentSnapshot::toJson() const
{
    QJsonObject json;
    json.insert(QStringLiteral("schema_version"), CurrentSchemaVersion);
    json.insert(QStringLiteral("document_id"), documentId);
    json.insert(QStringLiteral("organization_id"), organizationId);
    json.insert(QStringLiteral("document_type"), documentType);
    json.insert(QStringLiteral("template_id"), templateId);
    json.insert(QStringLiteral("template_revision"), templateRevision);
    json.insert(QStringLiteral("created_at_utc"), createdAtUtc);
    json.insert(QStringLiteral("source_revision"), sourceRevision);
    json.insert(QStringLiteral("company_profile"), companyProfile);
    json.insert(QStringLiteral("template_profile"), templateProfile);
    json.insert(QStringLiteral("content"), content);
    return json;
}

bool DocumentSnapshot::fromJson(const QJsonObject &json,
                                 DocumentSnapshot *snapshot,
                                 QString *error)
{
    if (!snapshot) {
        return fail(error, QStringLiteral("Snapshot destination is null."));
    }
    if (json.value(QStringLiteral("schema_version")).toInt(0) != CurrentSchemaVersion) {
        return fail(error, QStringLiteral("Unsupported document snapshot schema version."));
    }

    DocumentSnapshot candidate;
    candidate.documentId = json.value(QStringLiteral("document_id")).toString();
    candidate.organizationId = json.value(QStringLiteral("organization_id")).toString();
    candidate.documentType = json.value(QStringLiteral("document_type")).toString();
    candidate.templateId = json.value(QStringLiteral("template_id")).toString();
    candidate.templateRevision = json.value(QStringLiteral("template_revision")).toInt(0);
    candidate.createdAtUtc = json.value(QStringLiteral("created_at_utc")).toString();
    candidate.sourceRevision = json.value(QStringLiteral("source_revision")).toString();
    candidate.companyProfile = json.value(QStringLiteral("company_profile")).toObject();
    candidate.templateProfile = json.value(QStringLiteral("template_profile")).toObject();
    candidate.content = json.value(QStringLiteral("content")).toObject();

    if (!candidate.isValid(error)) {
        return false;
    }
    *snapshot = candidate;
    return true;
}

} // namespace electrocad
