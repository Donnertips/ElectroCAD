/* SPDX-License-Identifier: GPL-2.0-or-later */
#include "documentsnapshotstore.h"

#include <QFile>
#include <QJsonDocument>
#include <QJsonObject>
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
    snapshot.templateRevision = 3;
    snapshot.createdAtUtc = QStringLiteral("2026-12-26T21:00:00Z");
    snapshot.sourceRevision = QStringLiteral("project-rev-12");
    snapshot.companyProfile.insert(QStringLiteral("legal_name"), QStringLiteral("Empresa A, Lda."));
    snapshot.templateProfile.insert(QStringLiteral("footer"), QStringLiteral("Condições originais"));
    snapshot.content.insert(QStringLiteral("total"), 1234.56);
    snapshot.content.insert(QStringLiteral("currency"), QStringLiteral("EUR"));
    return snapshot;
}

void roundTripsImmutableSnapshot()
{
    QTemporaryDir directory;
    CHECK(directory.isValid());
    DocumentSnapshotStore store(directory.path());
    const DocumentSnapshot original = sample();
    QString error;
    CHECK(store.saveNew(original, &error));

    DocumentSnapshot loaded;
    CHECK(store.load(original.organizationId, original.documentId, &loaded, &error));
    CHECK(loaded.content == original.content);
    CHECK(loaded.companyProfile == original.companyProfile);
    CHECK(loaded.templateRevision == 3);
    CHECK(loaded.sourceRevision == QLatin1String("project-rev-12"));
    CHECK(!store.saveNew(original, &error));
}

void isolatesOrganizationsAndDocumentIds()
{
    QTemporaryDir directory;
    DocumentSnapshotStore store(directory.path());
    DocumentSnapshot first = sample();
    DocumentSnapshot second = sample();
    second.organizationId = QStringLiteral("org-b");
    QString error;
    CHECK(store.saveNew(first, &error));
    CHECK(store.saveNew(second, &error));
    CHECK(store.filePathFor(first.organizationId, first.documentId)
          != store.filePathFor(second.organizationId, second.documentId));
    DocumentSnapshot loaded;
    CHECK(!store.load(QStringLiteral("org-c"), first.documentId, &loaded, &error));
}

void detectsTampering()
{
    QTemporaryDir directory;
    DocumentSnapshotStore store(directory.path());
    const DocumentSnapshot original = sample();
    QString error;
    CHECK(store.saveNew(original, &error));

    QFile file(store.filePathFor(original.organizationId, original.documentId));
    CHECK(file.open(QIODevice::ReadOnly));
    QJsonObject envelope = QJsonDocument::fromJson(file.readAll()).object();
    file.close();
    QJsonObject payload = envelope.value(QStringLiteral("snapshot")).toObject();
    payload.insert(QStringLiteral("content"), QJsonObject{{QStringLiteral("total"), 0}});
    envelope.insert(QStringLiteral("snapshot"), payload);
    CHECK(file.open(QIODevice::WriteOnly | QIODevice::Truncate));
    file.write(QJsonDocument(envelope).toJson());
    file.close();

    DocumentSnapshot loaded;
    CHECK(!store.load(original.organizationId, original.documentId, &loaded, &error));
}

void rejectsIncompleteSnapshots()
{
    DocumentSnapshot invalid;
    QString error;
    CHECK(!invalid.isValid(&error));
}
} // namespace

int main()
{
    roundTripsImmutableSnapshot();
    isolatesOrganizationsAndDocumentIds();
    detectsTampering();
    rejectsIncompleteSnapshots();
    if (failures == 0) {
        std::cout << "document snapshot tests passed\n";
        return 0;
    }
    std::cerr << failures << " document snapshot test(s) failed\n";
    return 1;
}
