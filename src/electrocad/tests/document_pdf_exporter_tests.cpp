/* SPDX-License-Identifier: GPL-2.0-or-later */
#include "documentpdfexporter.h"
#include "quotationrevision.h"

#include <QFile>
#include <QGuiApplication>
#include <QJsonArray>
#include <QTemporaryDir>
#include <QRegularExpression>

#include <iostream>

using namespace electrocad;

namespace {
int failures = 0;
#define CHECK(condition) do { if (!(condition)) { std::cerr << "FAIL line " << __LINE__ << ": " #condition "\n"; ++failures; } } while (false)

DocumentSnapshot sample()
{
    DocumentSnapshot snapshot;
    snapshot.documentId = QStringLiteral("quotation-2026-001");
    snapshot.organizationId = QStringLiteral("org-a");
    snapshot.documentType = QStringLiteral("quotation");
    snapshot.templateId = QStringLiteral("quotation-default");
    snapshot.templateRevision = 2;
    snapshot.createdAtUtc = QStringLiteral("2026-12-26T21:00:00Z");
    snapshot.companyProfile = {
        {QStringLiteral("display_name"), QStringLiteral("Empresa de Teste")},
        {QStringLiteral("legal_name"), QStringLiteral("Empresa de Teste, Lda.")},
        {QStringLiteral("tax_id"), QStringLiteral("509000000")},
        {QStringLiteral("primary_color"), QStringLiteral("#17324D")}
    };
    snapshot.templateProfile = {
        {QStringLiteral("page_size"), QStringLiteral("A4")},
        {QStringLiteral("orientation"), QStringLiteral("portrait")},
        {QStringLiteral("accent_color"), QStringLiteral("#F2C94C")},
        {QStringLiteral("footer_text"), QStringLiteral("Proposta válida por 30 dias")}
    };
    QuotationRevision revision;
    revision.organizationId = QStringLiteral("org-a");
    revision.quotationId = QStringLiteral("Q-2026-001");
    revision.revision = 1;
    revision.status = QStringLiteral("draft");
    revision.customerName = QStringLiteral("Cliente Exemplo");
    revision.customerTaxId = QStringLiteral("501234567");
    revision.customerAddress = QStringLiteral("Rua de Teste, Aveiro");
    revision.customerEmail = QStringLiteral("cliente@example.test");
    revision.validUntil = QDate(2027, 1, 31);
    revision.paymentTerms = QStringLiteral("30 dias após adjudicação");
    revision.exclusions = QStringLiteral("Trabalhos de construção civil não incluídos.");
    revision.notes = QStringLiteral("Proposta sujeita a confirmação técnica.");
    revision.quotation.id = revision.quotationId;
    revision.quotation.currencyCode = QStringLiteral("EUR");
    QuotationLine line;
    line.id = QStringLiteral("LINE-001");
    line.kind = QStringLiteral("material");
    line.reference = QStringLiteral("PLC-001");
    line.description = QStringLiteral("Quadro de comando");
    line.manufacturer = QStringLiteral("Fabricante Exemplo");
    line.unit = QStringLiteral("un");
    line.quantityMilliUnits = 1000;
    line.costUnitPriceMinor = 5000;
    line.saleUnitPriceMinor = 12500;
    line.vatBasisPoints = 2300;
    revision.quotation.lines.append(line);
    snapshot.content = revision.toJson();
    return snapshot;
}

void exportsSearchablePdfFile()
{
    QTemporaryDir directory;
    CHECK(directory.isValid());
    const QString path = directory.filePath(QStringLiteral("quotation.pdf"));
    QString error;
    DocumentPdfExporter exporter;
    CHECK(exporter.exportSnapshot(sample(), path, &error));
    QFile file(path);
    CHECK(file.open(QIODevice::ReadOnly));
    const QByteArray header = file.read(5);
    CHECK(header == QByteArray("%PDF-"));
    CHECK(file.size() > 500);
}


void exportsQuotationCommercialLayoutWithMultiplePages()
{
    QTemporaryDir directory;
    CHECK(directory.isValid());
    DocumentSnapshot snapshot = sample();
    QuotationRevision revision;
    QString error;
    CHECK(QuotationRevision::fromJson(snapshot.content, &revision, &error));
    for (int i = 0; i < 55; ++i) {
        QuotationLine line;
        line.id = QStringLiteral("LINE-%1").arg(i + 2, 3, 10, QLatin1Char('0'));
        line.kind = QStringLiteral("material");
        line.reference = QStringLiteral("REF-%1").arg(i + 1);
        line.description = QStringLiteral(
            "Instalação e configuração de equipamento elétrico industrial com ensaios, "
            "identificação de condutores e documentação técnica de entrega ao cliente.");
        line.unit = QStringLiteral("un");
        line.quantityMilliUnits = 1000;
        line.costUnitPriceMinor = 2500;
        line.saleUnitPriceMinor = 7500;
        line.discountBasisPoints = 500;
        line.vatBasisPoints = 2300;
        revision.quotation.lines.append(line);
    }
    snapshot.content = revision.toJson();
    const QString path = directory.filePath(QStringLiteral("commercial-quotation.pdf"));
    DocumentPdfExporter exporter;
    CHECK(exporter.exportSnapshot(snapshot, path, &error));
    QFile file(path);
    CHECK(file.open(QIODevice::ReadOnly));
    const QByteArray pdf = file.readAll();
    CHECK(pdf.startsWith("%PDF-"));
    const QRegularExpression pagePattern(QStringLiteral("/Type\\s*/Page(?!s)"));
    int pageCount = 0;
    auto matches = pagePattern.globalMatch(QString::fromLatin1(pdf));
    while (matches.hasNext()) {
        matches.next();
        ++pageCount;
    }
    CHECK(pageCount > 1);
}

void paginatesLongDocumentContent()
{
    QTemporaryDir directory;
    CHECK(directory.isValid());
    DocumentSnapshot snapshot = sample();
    snapshot.documentType = QStringLiteral("technical_report");
    QJsonArray items;
    const QString longDescription = QStringLiteral(
        "Instalação e configuração de equipamento elétrico industrial com verificação "
        "de ligações, identificação de condutores, ensaios funcionais e documentação "
        "técnica detalhada para entrega ao cliente. ");
    for (int i = 0; i < 80; ++i) {
        items.append(QJsonObject{
            {QStringLiteral("description"), QStringLiteral("%1 — %2").arg(i + 1).arg(longDescription)},
            {QStringLiteral("quantity"), 1},
            {QStringLiteral("unit_price"), 12.5},
            {QStringLiteral("total"), 12.5}
        });
    }
    snapshot.content.insert(QStringLiteral("items"), items);
    const QString path = directory.filePath(QStringLiteral("long-quotation.pdf"));
    QString error;
    DocumentPdfExporter exporter;
    CHECK(exporter.exportSnapshot(snapshot, path, &error));
    QFile file(path);
    CHECK(file.open(QIODevice::ReadOnly));
    const QByteArray pdf = file.readAll();
    const QRegularExpression pagePattern(QStringLiteral("/Type\\s*/Page(?!s)"));
    int pageCount = 0;
    auto matches = pagePattern.globalMatch(QString::fromLatin1(pdf));
    while (matches.hasNext()) {
        matches.next();
        ++pageCount;
    }
    CHECK(pageCount > 1);
}

void paginatesSingleOversizedField()
{
    QTemporaryDir directory;
    CHECK(directory.isValid());
    DocumentSnapshot snapshot = sample();
    snapshot.documentType = QStringLiteral("technical_report");
    QString longText;
    for (int i = 0; i < 1800; ++i) {
        longText += QStringLiteral("Descrição técnica extensa com identificação de circuito, "
                                   "características elétricas e notas de montagem. ");
    }
    snapshot.content.insert(QStringLiteral("technical_notes"), longText);
    // A later metadata field must remain in document flow after the long field
    // has advanced through several pages.
    snapshot.content.insert(QStringLiteral("zz_following_field"),
                            QStringLiteral("Campo seguinte após as notas técnicas."));
    const QString path = directory.filePath(QStringLiteral("oversized-field.pdf"));
    QString error;
    DocumentPdfExporter exporter;
    CHECK(exporter.exportSnapshot(snapshot, path, &error));
    QFile file(path);
    CHECK(file.open(QIODevice::ReadOnly));
    const QByteArray pdf = file.readAll();
    const QRegularExpression pagePattern(QStringLiteral("/Type\\s*/Page(?!s)"));
    int pageCount = 0;
    auto matches = pagePattern.globalMatch(QString::fromLatin1(pdf));
    while (matches.hasNext()) {
        matches.next();
        ++pageCount;
    }
    CHECK(pageCount > 1);
}

void rejectsInvalidSnapshotAndPath()
{
    DocumentPdfExporter exporter;
    QString error;
    DocumentSnapshot invalid;
    CHECK(!exporter.exportSnapshot(invalid, QStringLiteral("invalid.pdf"), &error));
    CHECK(!exporter.exportSnapshot(sample(), QString(), &error));
}
} // namespace

int main(int argc, char **argv)
{
    QGuiApplication app(argc, argv);
    exportsSearchablePdfFile();
    exportsQuotationCommercialLayoutWithMultiplePages();
    paginatesLongDocumentContent();
    paginatesSingleOversizedField();
    rejectsInvalidSnapshotAndPath();
    if (failures == 0) {
        std::cout << "document PDF exporter tests passed\n";
        return 0;
    }
    std::cerr << failures << " document PDF exporter test(s) failed\n";
    return 1;
}
