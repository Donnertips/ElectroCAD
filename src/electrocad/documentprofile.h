/* SPDX-License-Identifier: GPL-2.0-or-later */
#pragma once

#include <QJsonObject>
#include <QString>
#include <QVector>

namespace electrocad {

// Stable identifiers are persisted in project/company settings; labels are translated by the UI.
struct DocumentTemplateProfile {
    QString id;
    QString documentType; // quotation, electrical_schematic, project_cover, bill_of_materials, technical_report, panel_layout
    QString displayName;
    int revision = 1;
    QString pageSize = QStringLiteral("A4");
    QString orientation = QStringLiteral("portrait");
    bool showLogo = true;
    bool showCompanyDetails = true;
    QString headerText;
    QString footerText;
    QString accentColor = QStringLiteral("#F2C94C");
    QJsonObject options;

    bool isValid(QString *error = nullptr) const;
    QJsonObject toJson() const;
    static bool fromJson(const QJsonObject &json,
                         DocumentTemplateProfile *profile,
                         QString *error = nullptr);
};

struct CompanyDocumentProfile {
    static constexpr int CurrentSchemaVersion = 1;

    QString organizationId;
    QString displayName;
    QString legalName;
    QString taxId;
    QString address;
    QString phone;
    QString email;
    QString website;
    QString logoPath;
    QString signaturePath;
    QString primaryColor = QStringLiteral("#17324D");
    QString accentColor = QStringLiteral("#F2C94C");
    QVector<DocumentTemplateProfile> templates;

    bool isValid(QString *error = nullptr) const;
    QJsonObject toJson() const;
    static bool fromJson(const QJsonObject &json,
                         CompanyDocumentProfile *profile,
                         QString *error = nullptr);
};

} // namespace electrocad
