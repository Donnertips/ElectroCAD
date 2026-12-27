/* SPDX-License-Identifier: GPL-2.0-or-later */
#include "documentpdfexporter.h"

#include <QFile>
#include <QGuiApplication>
#include <QJsonArray>
#include <QTemporaryDir>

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
    snapshot.content = {
        {QStringLiteral("client"), QStringLiteral("Cliente Exemplo")},
        {QStringLiteral("total"), 1234.56},
        {QStringLiteral("currency"), QStringLiteral("EUR")},
        {QStringLiteral("items"), QJsonArray{
            QJsonObject{{QStringLiteral("description"), QStringLiteral("Quadro de comando")},
                        {QStringLiteral("quantity"), 1},
                        {QStringLiteral("unit_price"), 1234.56},
                        {QStringLiteral("total"), 1234.56}}
        }}
    };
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
    rejectsInvalidSnapshotAndPath();
    if (failures == 0) {
        std::cout << "document PDF exporter tests passed\n";
        return 0;
    }
    std::cerr << failures << " document PDF exporter test(s) failed\n";
    return 1;
}
