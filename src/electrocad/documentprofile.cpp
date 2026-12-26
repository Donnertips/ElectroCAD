/* SPDX-License-Identifier: GPL-2.0-or-later */
#include "documentprofile.h"

#include <QColor>
#include <QJsonArray>
#include <QSet>

namespace electrocad {
namespace {

bool fail(QString *error, const QString &message)
{
    if (error) {
        *error = message;
    }
    return false;
}

bool validColor(const QString &value)
{
    return QColor::isValidColor(value);
}

bool supportedDocumentType(const QString &type)
{
    static const QSet<QString> supported{
        QStringLiteral("quotation"),
        QStringLiteral("electrical_schematic"),
        QStringLiteral("project_cover"),
        QStringLiteral("bill_of_materials"),
        QStringLiteral("technical_report"),
        QStringLiteral("panel_layout")
    };
    return supported.contains(type);
}

} // namespace

bool DocumentTemplateProfile::isValid(QString *error) const
{
    if (id.trimmed().isEmpty()) {
        return fail(error, QStringLiteral("Template id is required."));
    }
    if (!supportedDocumentType(documentType)) {
        return fail(error, QStringLiteral("Unsupported document type."));
    }
    if (displayName.trimmed().isEmpty()) {
        return fail(error, QStringLiteral("Template display name is required."));
    }
    if (revision < 1) {
        return fail(error, QStringLiteral("Template revision must be positive."));
    }
    if (pageSize != QLatin1String("A4") && pageSize != QLatin1String("A3")
        && pageSize != QLatin1String("Letter")) {
        return fail(error, QStringLiteral("Unsupported page size."));
    }
    if (orientation != QLatin1String("portrait")
        && orientation != QLatin1String("landscape")) {
        return fail(error, QStringLiteral("Unsupported page orientation."));
    }
    if (!validColor(accentColor)) {
        return fail(error, QStringLiteral("Template accent color is invalid."));
    }
    return true;
}

QJsonObject DocumentTemplateProfile::toJson() const
{
    QJsonObject json;
    json.insert(QStringLiteral("id"), id);
    json.insert(QStringLiteral("document_type"), documentType);
    json.insert(QStringLiteral("display_name"), displayName);
    json.insert(QStringLiteral("revision"), revision);
    json.insert(QStringLiteral("page_size"), pageSize);
    json.insert(QStringLiteral("orientation"), orientation);
    json.insert(QStringLiteral("show_logo"), showLogo);
    json.insert(QStringLiteral("show_company_details"), showCompanyDetails);
    json.insert(QStringLiteral("header_text"), headerText);
    json.insert(QStringLiteral("footer_text"), footerText);
    json.insert(QStringLiteral("accent_color"), accentColor);
    json.insert(QStringLiteral("options"), options);
    return json;
}

bool DocumentTemplateProfile::fromJson(const QJsonObject &json,
                                       DocumentTemplateProfile *profile,
                                       QString *error)
{
    if (!profile) {
        return fail(error, QStringLiteral("Template destination is null."));
    }

    DocumentTemplateProfile candidate;
    candidate.id = json.value(QStringLiteral("id")).toString();
    candidate.documentType = json.value(QStringLiteral("document_type")).toString();
    candidate.displayName = json.value(QStringLiteral("display_name")).toString();
    candidate.revision = json.value(QStringLiteral("revision")).toInt(1);
    candidate.pageSize = json.value(QStringLiteral("page_size")).toString(QStringLiteral("A4"));
    candidate.orientation = json.value(QStringLiteral("orientation")).toString(QStringLiteral("portrait"));
    candidate.showLogo = json.value(QStringLiteral("show_logo")).toBool(true);
    candidate.showCompanyDetails = json.value(QStringLiteral("show_company_details")).toBool(true);
    candidate.headerText = json.value(QStringLiteral("header_text")).toString();
    candidate.footerText = json.value(QStringLiteral("footer_text")).toString();
    candidate.accentColor = json.value(QStringLiteral("accent_color")).toString(QStringLiteral("#F2C94C"));
    candidate.options = json.value(QStringLiteral("options")).toObject();

    if (!candidate.isValid(error)) {
        return false;
    }
    *profile = candidate;
    return true;
}

bool CompanyDocumentProfile::isValid(QString *error) const
{
    if (organizationId.trimmed().isEmpty()) {
        return fail(error, QStringLiteral("Organization id is required."));
    }
    if (displayName.trimmed().isEmpty()) {
        return fail(error, QStringLiteral("Company display name is required."));
    }
    if (!validColor(primaryColor) || !validColor(accentColor)) {
        return fail(error, QStringLiteral("Company brand colors must be valid colors."));
    }

    QSet<QString> ids;
    for (const DocumentTemplateProfile &item : templates) {
        QString templateError;
        if (!item.isValid(&templateError)) {
            return fail(error, templateError);
        }
        if (ids.contains(item.id)) {
            return fail(error, QStringLiteral("Template ids must be unique within an organization."));
        }
        ids.insert(item.id);
    }
    return true;
}

QJsonObject CompanyDocumentProfile::toJson() const
{
    QJsonObject json;
    json.insert(QStringLiteral("schema_version"), CurrentSchemaVersion);
    json.insert(QStringLiteral("organization_id"), organizationId);
    json.insert(QStringLiteral("display_name"), displayName);
    json.insert(QStringLiteral("legal_name"), legalName);
    json.insert(QStringLiteral("tax_id"), taxId);
    json.insert(QStringLiteral("address"), address);
    json.insert(QStringLiteral("phone"), phone);
    json.insert(QStringLiteral("email"), email);
    json.insert(QStringLiteral("website"), website);
    json.insert(QStringLiteral("logo_path"), logoPath);
    json.insert(QStringLiteral("signature_path"), signaturePath);
    json.insert(QStringLiteral("primary_color"), primaryColor);
    json.insert(QStringLiteral("accent_color"), accentColor);

    QJsonArray templateArray;
    for (const DocumentTemplateProfile &item : templates) {
        templateArray.append(item.toJson());
    }
    json.insert(QStringLiteral("templates"), templateArray);
    return json;
}

bool CompanyDocumentProfile::fromJson(const QJsonObject &json,
                                      CompanyDocumentProfile *profile,
                                      QString *error)
{
    if (!profile) {
        return fail(error, QStringLiteral("Company profile destination is null."));
    }
    const int schemaVersion = json.value(QStringLiteral("schema_version")).toInt(0);
    if (schemaVersion != CurrentSchemaVersion) {
        return fail(error, QStringLiteral("Unsupported company document profile schema version."));
    }

    CompanyDocumentProfile candidate;
    candidate.organizationId = json.value(QStringLiteral("organization_id")).toString();
    candidate.displayName = json.value(QStringLiteral("display_name")).toString();
    candidate.legalName = json.value(QStringLiteral("legal_name")).toString();
    candidate.taxId = json.value(QStringLiteral("tax_id")).toString();
    candidate.address = json.value(QStringLiteral("address")).toString();
    candidate.phone = json.value(QStringLiteral("phone")).toString();
    candidate.email = json.value(QStringLiteral("email")).toString();
    candidate.website = json.value(QStringLiteral("website")).toString();
    candidate.logoPath = json.value(QStringLiteral("logo_path")).toString();
    candidate.signaturePath = json.value(QStringLiteral("signature_path")).toString();
    candidate.primaryColor = json.value(QStringLiteral("primary_color")).toString(QStringLiteral("#17324D"));
    candidate.accentColor = json.value(QStringLiteral("accent_color")).toString(QStringLiteral("#F2C94C"));

    const QJsonArray templateArray = json.value(QStringLiteral("templates")).toArray();
    for (const QJsonValue &value : templateArray) {
        if (!value.isObject()) {
            return fail(error, QStringLiteral("Template entry must be an object."));
        }
        DocumentTemplateProfile item;
        if (!DocumentTemplateProfile::fromJson(value.toObject(), &item, error)) {
            return false;
        }
        candidate.templates.append(item);
    }

    if (!candidate.isValid(error)) {
        return false;
    }
    *profile = candidate;
    return true;
}

} // namespace electrocad
