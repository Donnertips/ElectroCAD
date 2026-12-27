/* SPDX-License-Identifier: GPL-2.0-or-later */
#include "quotationrevisionstore.h"

#include <QDir>
#include <QFile>
#include <QTemporaryDir>
#include <iostream>

using namespace electrocad;
namespace {
int failures = 0;
#define CHECK(x) do { if (!(x)) { std::cerr << "FAIL line " << __LINE__ << ": " #x "\n"; ++failures; } } while (false)

QuotationRevision sample(int number, const QString &status = QStringLiteral("draft"))
{
    QuotationRevision r;
    r.organizationId = QStringLiteral("org-A");
    r.quotationId = QStringLiteral("Q-2026-001");
    r.revision = number;
    r.status = status;
    r.customerName = QStringLiteral("Cliente exemplo");
    r.customerTaxId = QStringLiteral("PT123456789");
    r.customerAddress = QStringLiteral("Aveiro");
    r.customerEmail = QStringLiteral("cliente@example.test");
    r.validUntil = QDate::currentDate().addDays(30);
    r.paymentTerms = QStringLiteral("30 dias");
    r.exclusions = QStringLiteral("Obras civis");
    r.notes = QStringLiteral("Proposta sujeita a confirmação");
    r.quotation.id = r.quotationId;
    QuotationLine line;
    line.id = QStringLiteral("L1");
    line.kind = QStringLiteral("service");
    line.description = QStringLiteral("Serviço");
    line.unit = QStringLiteral("un");
    line.saleUnitPriceMinor = 10000;
    line.costUnitPriceMinor = 5000;
    r.quotation.lines.append(line);
    return r;
}

void roundTripsRevisionAndMetadata()
{
    QTemporaryDir dir;
    QuotationRevisionStore store(dir.path());
    const QuotationRevision original = sample(1, QStringLiteral("sent"));
    CHECK(store.saveNewRevision(original));
    QuotationRevision loaded;
    CHECK(store.loadRevision("org-A", "Q-2026-001", 1, &loaded));
    CHECK(loaded.status == QStringLiteral("sent"));
    CHECK(loaded.customerTaxId == original.customerTaxId);
    CHECK(loaded.validUntil == original.validUntil);
    CHECK(loaded.quotation.toJson() == original.quotation.toJson());
}

void revisionsAreAppendOnlyAndListed()
{
    QTemporaryDir dir;
    QuotationRevisionStore store(dir.path());
    CHECK(store.saveNewRevision(sample(1)));
    CHECK(!store.saveNewRevision(sample(1, QStringLiteral("sent"))));
    CHECK(!store.saveNewRevision(sample(3, QStringLiteral("sent"))));
    CHECK(store.saveNewRevision(sample(2, QStringLiteral("sent"))));
    CHECK(store.saveNewRevision(sample(3, QStringLiteral("approved"))));
    const QVector<int> found = store.revisions("org-A", "Q-2026-001");
    CHECK(found.size() == 3);
    CHECK(found.at(0) == 1 && found.at(1) == 2 && found.at(2) == 3);
    QuotationRevision first;
    CHECK(store.loadRevision("org-A", "Q-2026-001", 1, &first));
    CHECK(first.status == QStringLiteral("draft"));
}

void isolatesOrganizationsAndDetectsTampering()
{
    QTemporaryDir dir;
    QuotationRevisionStore store(dir.path());
    CHECK(store.saveNewRevision(sample(1)));
    QuotationRevision loaded;
    CHECK(!store.loadRevision("org-B", "Q-2026-001", 1, &loaded));
    const QString path = store.filePathFor("org-A", "Q-2026-001", 1);
    QFile file(path);
    CHECK(file.open(QIODevice::ReadWrite));
    QByteArray bytes = file.readAll();
    bytes.replace("Cliente exemplo", "Cliente adulterado");
    file.resize(0);
    file.seek(0);
    file.write(bytes);
    file.close();
    CHECK(!store.loadRevision("org-A", "Q-2026-001", 1, &loaded));
}

void rejectsInvalidStatusAndIdentity()
{
    QuotationRevision r = sample(1);
    r.status = QStringLiteral("paid");
    CHECK(!r.isValid());
    r = sample(1);
    r.quotation.id = QStringLiteral("OTHER");
    CHECK(!r.isValid());
    r = sample(0);
    CHECK(!r.isValid());
    r = sample(1);
    r.validUntil = QDate::currentDate().addDays(-1);
    CHECK(r.isValid());
}
}
int main()
{
    roundTripsRevisionAndMetadata();
    revisionsAreAppendOnlyAndListed();
    isolatesOrganizationsAndDetectsTampering();
    rejectsInvalidStatusAndIdentity();
    return failures == 0 ? 0 : 1;
}
