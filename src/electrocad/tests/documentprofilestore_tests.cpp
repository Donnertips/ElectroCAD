/* SPDX-License-Identifier: GPL-2.0-or-later */
#include "documentprofilestore.h"

#include <QDir>
#include <QFile>
#include <QTemporaryDir>

#include <iostream>

using namespace electrocad;

namespace {
int failures = 0;
#define CHECK(condition) do { if (!(condition)) { std::cerr << "FAIL line " << __LINE__ << ": " #condition << "\n"; ++failures; } } while (false)

CompanyDocumentProfile sample(const QString &id, const QString &name)
{
    CompanyDocumentProfile profile;
    profile.organizationId = id;
    profile.displayName = name;
    profile.taxId = QStringLiteral("PT123456789");
    return profile;
}

void savesAndLoadsOrganizationsIndependently()
{
    QTemporaryDir directory;
    CHECK(directory.isValid());
    DocumentProfileStore store(directory.path());
    const auto first = sample(QStringLiteral("org-a"), QStringLiteral("Empresa A"));
    const auto second = sample(QStringLiteral("org-b"), QStringLiteral("Empresa B"));
    QString error;
    CHECK(store.save(first, &error));
    CHECK(store.save(second, &error));
    CHECK(store.filePathForOrganization(first.organizationId)
          != store.filePathForOrganization(second.organizationId));

    CompanyDocumentProfile loaded;
    CHECK(store.load(QStringLiteral("org-a"), &loaded, &error));
    CHECK(loaded.displayName == QLatin1String("Empresa A"));
    CHECK(store.load(QStringLiteral("org-b"), &loaded, &error));
    CHECK(loaded.displayName == QLatin1String("Empresa B"));
}

void rejectsInvalidAndUnknownOrganizations()
{
    QTemporaryDir directory;
    DocumentProfileStore store(directory.path());
    QString error;
    CompanyDocumentProfile loaded;
    CHECK(!store.load(QStringLiteral("missing"), &loaded, &error));
    CHECK(!store.save(sample(QString(), QStringLiteral("Sem ID")), &error));
    CHECK(store.remove(QStringLiteral("missing"), &error));
}

void detectsCorruptStoredProfile()
{
    QTemporaryDir directory;
    DocumentProfileStore store(directory.path());
    const QString path = store.filePathForOrganization(QStringLiteral("org-corrupt"));
    CHECK(QDir().mkpath(directory.path()));
    QFile file(path);
    CHECK(file.open(QIODevice::WriteOnly));
    file.write("{not-json");
    file.close();

    CompanyDocumentProfile loaded;
    QString error;
    CHECK(!store.load(QStringLiteral("org-corrupt"), &loaded, &error));
}
} // namespace

int main()
{
    savesAndLoadsOrganizationsIndependently();
    rejectsInvalidAndUnknownOrganizations();
    detectsCorruptStoredProfile();
    return failures == 0 ? 0 : 1;
}
