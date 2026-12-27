/* SPDX-License-Identifier: GPL-2.0-or-later */
#include "documentsnapshotstore.h"

#include <QCryptographicHash>
#include <QDir>
#include <QFile>
#include <QFileInfo>
#include <QJsonDocument>
#include <QLockFile>
#include <QJsonParseError>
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

QString digest(const QByteArray &bytes)
{
    return QString::fromLatin1(
        QCryptographicHash::hash(bytes, QCryptographicHash::Sha256).toHex());
}

QString safeKey(const QString &value)
{
    return digest(value.toUtf8());
}

QByteArray canonicalPayload(const QJsonObject &snapshot)
{
    return QJsonDocument(snapshot).toJson(QJsonDocument::Compact);
}

} // namespace

DocumentSnapshotStore::DocumentSnapshotStore(QString rootDirectory)
    : m_rootDirectory(std::move(rootDirectory))
{
    if (m_rootDirectory.isEmpty()) {
        m_rootDirectory = QStandardPaths::writableLocation(QStandardPaths::AppDataLocation)
            + QStringLiteral("/issued-documents");
    }
}

QString DocumentSnapshotStore::filePathFor(const QString &organizationId,
                                           const QString &documentId) const
{
    if (organizationId.trimmed().isEmpty() || documentId.trimmed().isEmpty()) {
        return {};
    }
    return QDir(m_rootDirectory).filePath(
        safeKey(organizationId) + QLatin1Char('/') + safeKey(documentId)
        + QStringLiteral(".json"));
}

bool DocumentSnapshotStore::saveNew(const DocumentSnapshot &snapshot, QString *error) const
{
    if (!snapshot.isValid(error)) {
        return false;
    }

    const QString path = filePathFor(snapshot.organizationId, snapshot.documentId);
    if (path.isEmpty()) {
        return fail(error, QStringLiteral("Document and organization identifiers are required."));
    }
    if (!QDir().mkpath(QFileInfo(path).absolutePath())) {
        return fail(error, QStringLiteral("Could not create issued-document storage directory."));
    }

    // Serialize competing writers for the same document ID before checking
    // existence, so two application instances cannot replace each other's file.
    QLockFile lock(path + QStringLiteral(".lock"));
    if (!lock.tryLock(5000)) {
        return fail(error, QStringLiteral("Could not acquire the issued-document snapshot lock."));
    }
    if (QFile::exists(path)) {
        return fail(error, QStringLiteral("An issued document snapshot with this ID already exists."));
    }

    const QJsonObject payload = snapshot.toJson();
    const QByteArray bytes = canonicalPayload(payload);
    QJsonObject envelope;
    envelope.insert(QStringLiteral("snapshot"), payload);
    envelope.insert(QStringLiteral("sha256"), digest(bytes));

    QSaveFile file(path);
    if (!file.open(QIODevice::WriteOnly)) {
        return fail(error, file.errorString());
    }
    const QByteArray serialized = QJsonDocument(envelope).toJson(QJsonDocument::Indented);
    if (file.write(serialized) != serialized.size()) {
        file.cancelWriting();
        return fail(error, file.errorString());
    }
    if (!file.commit()) {
        return fail(error, file.errorString());
    }
    return true;
}

bool DocumentSnapshotStore::load(const QString &organizationId,
                                 const QString &documentId,
                                 DocumentSnapshot *snapshot,
                                 QString *error) const
{
    if (!snapshot) {
        return fail(error, QStringLiteral("Snapshot destination is null."));
    }
    const QString path = filePathFor(organizationId, documentId);
    if (path.isEmpty()) {
        return fail(error, QStringLiteral("Document and organization identifiers are required."));
    }

    QFile file(path);
    if (!file.open(QIODevice::ReadOnly)) {
        return fail(error, file.errorString());
    }
    QJsonParseError parseError;
    const QJsonDocument envelope = QJsonDocument::fromJson(file.readAll(), &parseError);
    if (parseError.error != QJsonParseError::NoError || !envelope.isObject()) {
        return fail(error, QStringLiteral("Issued-document snapshot file is invalid."));
    }

    const QJsonObject root = envelope.object();
    const QJsonObject payload = root.value(QStringLiteral("snapshot")).toObject();
    const QString expectedDigest = root.value(QStringLiteral("sha256")).toString();
    if (payload.isEmpty() || expectedDigest.isEmpty()
        || digest(canonicalPayload(payload)) != expectedDigest) {
        return fail(error, QStringLiteral("Issued-document snapshot integrity check failed."));
    }

    DocumentSnapshot candidate;
    if (!DocumentSnapshot::fromJson(payload, &candidate, error)) {
        return false;
    }
    if (candidate.organizationId != organizationId || candidate.documentId != documentId) {
        return fail(error, QStringLiteral("Stored snapshot identifiers do not match the requested document."));
    }
    *snapshot = candidate;
    return true;
}

} // namespace electrocad
