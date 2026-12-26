/* SPDX-License-Identifier: GPL-2.0-or-later */
#include "documentprofile.h"

#include <iostream>

using namespace electrocad;

namespace {
int failures = 0;
#define CHECK(condition) do { if (!(condition)) { std::cerr << "FAIL line " << __LINE__ << ": " #condition << "\n"; ++failures; } } while (false)

CompanyDocumentProfile sample()
{
    CompanyDocumentProfile profile;
    profile.organizationId = QStringLiteral("org-demo");
    profile.displayName = QStringLiteral("Empresa Demonstração");
    profile.legalName = QStringLiteral("Empresa Demonstração, Lda.");
    profile.taxId = QStringLiteral("PT123456789");
    profile.address = QStringLiteral("Aveiro, Portugal");
    profile.phone = QStringLiteral("+351 234 000 000");
    profile.email = QStringLiteral("geral@example.pt");
    profile.website = QStringLiteral("https://example.pt");
    profile.logoPath = QStringLiteral("branding/logo.png");

    DocumentTemplateProfile quotation;
    quotation.id = QStringLiteral("quotation-default");
    quotation.documentType = QStringLiteral("quotation");
    quotation.displayName = QStringLiteral("Orçamento comercial");
    quotation.orientation = QStringLiteral("portrait");
    quotation.footerText = QStringLiteral("Validade e condições de pagamento");
    quotation.options.insert(QStringLiteral("show_totals"), true);
    profile.templates.append(quotation);

    DocumentTemplateProfile schematic;
    schematic.id = QStringLiteral("schematic-default");
    schematic.documentType = QStringLiteral("electrical_schematic");
    schematic.displayName = QStringLiteral("Esquema elétrico");
    schematic.pageSize = QStringLiteral("A3");
    schematic.orientation = QStringLiteral("landscape");
    schematic.options.insert(QStringLiteral("show_cross_references"), true);
    profile.templates.append(schematic);
    return profile;
}

void roundTripsCompanyAndDistinctTemplates()
{
    const CompanyDocumentProfile original = sample();
    CHECK(original.isValid());
    CompanyDocumentProfile restored;
    QString error;
    CHECK(CompanyDocumentProfile::fromJson(original.toJson(), &restored, &error));
    CHECK(restored.organizationId == original.organizationId);
    CHECK(restored.taxId == original.taxId);
    CHECK(restored.logoPath == original.logoPath);
    CHECK(restored.templates.size() == 2);
    CHECK(restored.templates.at(0).documentType == QLatin1String("quotation"));
    CHECK(restored.templates.at(1).documentType == QLatin1String("electrical_schematic"));
    CHECK(restored.templates.at(0).orientation == QLatin1String("portrait"));
    CHECK(restored.templates.at(1).pageSize == QLatin1String("A3"));
    CHECK(restored.templates.at(1).orientation == QLatin1String("landscape"));
}

void rejectsCrossOrganizationOrInvalidProfiles()
{
    CompanyDocumentProfile invalid = sample();
    invalid.organizationId.clear();
    CHECK(!invalid.isValid());

    invalid = sample();
    invalid.accentColor = QStringLiteral("not-a-color");
    CHECK(!invalid.isValid());

    invalid = sample();
    invalid.templates.append(invalid.templates.first());
    CHECK(!invalid.isValid());
}

void rejectsUnknownSchemaAndDocumentKinds()
{
    CompanyDocumentProfile restored;
    QString error;
    QJsonObject unknownVersion = sample().toJson();
    unknownVersion.insert(QStringLiteral("schema_version"), 99);
    CHECK(!CompanyDocumentProfile::fromJson(unknownVersion, &restored, &error));

    DocumentTemplateProfile invalid;
    invalid.id = QStringLiteral("bad");
    invalid.documentType = QStringLiteral("unknown");
    invalid.displayName = QStringLiteral("Unknown");
    CHECK(!invalid.isValid());
}
} // namespace

int main()
{
    roundTripsCompanyAndDistinctTemplates();
    rejectsCrossOrganizationOrInvalidProfiles();
    rejectsUnknownSchemaAndDocumentKinds();
    return failures == 0 ? 0 : 1;
}
