/* SPDX-License-Identifier: GPL-2.0-or-later */
#include "documentprofilestore.h"

#include <QCryptographicHash>
#include <QDir>
#include <QFile>
#include <QJsonDocument>
#include <QSaveFile>
#include <QStandardPaths>

#include <utility>

namespace electrocad {
namespace {

bool fail(QString *error, const QString &message)
{
    if (error) {
        *error = message;
    }
    return false;
}

QString organizationKey(const QString &organizationId)
{
    return QString::fromLatin1(
        QCryptographicHash::hash(organizationId.toUtf8(), QCryptographicHash::Sha256).toHex());
}

} // namespace

DocumentProfileStore::DocumentProfileStore(QString rootDirectory)
    : m_rootDirectory(std::move(rootDirectory))
{
    if (m_rootDirectory.isEmpty()) {
        m_rootDirectory = QStandardPaths::writableLocation(QStandardPaths::AppConfigLocation)
            + QStringLiteral("/company-documents");
    }
}

QString DocumentProfileStore::filePathForOrganization(const QString &organizationId) const
{
    if (organizationId.trimmed().isEmpty()) {
        return {};
    }
    return QDir(m_rootDirectory).filePath(organizationKey(organizationId)
                                          + QStringLiteral(".json"));
}

bool DocumentProfileStore::save(const CompanyDocumentProfile &profile, QString *error) const
{
    if (!profile.isValid(error)) {
        return false;
    }

    const QString path = filePathForOrganization(profile.organizationId);
    if (path.isEmpty()) {
        return fail(error, QStringLiteral("Organization id is required."));
    }

    if (!QDir().mkpath(m_rootDirectory)) {
        return fail(error, QStringLiteral("Could not create company document storage directory."));
    }

    QSaveFile file(path);
    if (!file.open(QIODevice::WriteOnly)) {
        return fail(error, file.errorString());
    }

    const QByteArray payload = QJsonDocument(profile.toJson()).toJson(QJsonDocument::Indented);
    if (file.write(payload) != payload.size()) {
        file.cancelWriting();
        return fail(error, file.errorString());
    }
    if (!file.commit()) {
        return fail(error, file.errorString());
    }
    return true;
}

bool DocumentProfileStore::load(const QString &organizationId,
                                CompanyDocumentProfile *profile,
                                QString *error) const
{
    if (organizationId.trimmed().isEmpty() || !profile) {
        return fail(error, QStringLiteral("Organization id and destination profile are required."));
    }

    QFile file(filePathForOrganization(organizationId));
    if (!file.open(QIODevice::ReadOnly)) {
        return fail(error, file.errorString());
    }

    QJsonParseError parseError;
    const QJsonDocument document = QJsonDocument::fromJson(file.readAll(), &parseError);
    if (parseError.error != QJsonParseError::NoError || !document.isObject()) {
        return fail(error, QStringLiteral("Company document profile JSON is invalid."));
    }

    CompanyDocumentProfile candidate;
    if (!CompanyDocumentProfile::fromJson(document.object(), &candidate, error)) {
        return false;
    }
    if (candidate.organizationId != organizationId) {
        return fail(error, QStringLiteral("Stored profile organization does not match the requested organization."));
    }

    *profile = candidate;
    return true;
}

bool DocumentProfileStore::remove(const QString &organizationId, QString *error) const
{
    if (organizationId.trimmed().isEmpty()) {
        return fail(error, QStringLiteral("Organization id is required."));
    }

    const QString path = filePathForOrganization(organizationId);
    if (!QFile::exists(path)) {
        return true;
    }
    if (!QFile::remove(path)) {
        return fail(error, QStringLiteral("Could not remove company document profile."));
    }
    return true;
}

} // namespace electrocad
