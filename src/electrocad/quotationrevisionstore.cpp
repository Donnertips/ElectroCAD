/* SPDX-License-Identifier: GPL-2.0-or-later */
#include "quotationrevisionstore.h"

#include <QCryptographicHash>
#include <QDir>
#include <QFile>
#include <QFileInfo>
#include <QJsonDocument>
#include <QJsonParseError>
#include <QLockFile>
#include <QSaveFile>
#include <QStandardPaths>

#include <algorithm>
#include <limits>
#include <utility>

namespace electrocad {
namespace {
bool fail(QString *error, const QString &message)
{
    if (error) *error = message;
    return false;
}
QString key(const QString &value)
{
    return QString::fromLatin1(QCryptographicHash::hash(value.toUtf8(),
        QCryptographicHash::Sha256).toHex());
}
QByteArray payloadBytes(const QJsonObject &object)
{
    return QJsonDocument(object).toJson(QJsonDocument::Compact);
}
QString digest(const QByteArray &bytes)
{
    return QString::fromLatin1(QCryptographicHash::hash(bytes,
        QCryptographicHash::Sha256).toHex());
}
}

QuotationRevisionStore::QuotationRevisionStore(QString rootDirectory)
    : m_rootDirectory(std::move(rootDirectory))
{
    if (m_rootDirectory.isEmpty())
        m_rootDirectory = QStandardPaths::writableLocation(QStandardPaths::AppDataLocation)
            + QStringLiteral("/quotations");
}

QString QuotationRevisionStore::filePathFor(const QString &organizationId,
                                             const QString &quotationId,
                                             int revisionNumber) const
{
    if (organizationId.trimmed().isEmpty() || quotationId.trimmed().isEmpty()
        || revisionNumber < 1) return {};
    return QDir(m_rootDirectory).filePath(key(organizationId) + QLatin1Char('/')
        + key(quotationId) + QLatin1Char('/') + QString::number(revisionNumber)
        + QStringLiteral(".json"));
}

bool QuotationRevisionStore::saveNewRevision(const QuotationRevision &revision,
                                              QString *error) const
{
    if (!revision.isValid(error)) return false;
    const QString path = filePathFor(revision.organizationId, revision.quotationId,
                                     revision.revision);
    if (path.isEmpty()) return fail(error, QStringLiteral("Invalid quotation revision path."));
    if (!QDir().mkpath(QFileInfo(path).absolutePath()))
        return fail(error, QStringLiteral("Could not create quotation revision directory."));

    // Serialize all revisions of one quotation, not just writers targeting
    // the same revision number. This prevents gaps and concurrent reordering.
    const QString quotationDirectory = QFileInfo(path).absolutePath();
    QLockFile lock(QDir(quotationDirectory).filePath(QStringLiteral(".quotation.lock")));
    if (!lock.tryLock(5000))
        return fail(error, QStringLiteral("Could not lock quotation revision history."));
    const QVector<int> existingRevisions = revisions(revision.organizationId,
                                                       revision.quotationId, error);
    if (!existingRevisions.isEmpty()
        && existingRevisions.constLast() == std::numeric_limits<int>::max())
        return fail(error, QStringLiteral("Quotation revision counter is exhausted."));
    const int expectedRevision = existingRevisions.isEmpty()
        ? 1 : existingRevisions.constLast() + 1;
    if (revision.revision != expectedRevision)
        return fail(error, QStringLiteral("Quotation revisions must be appended in sequence."));
    if (QFile::exists(path))
        return fail(error, QStringLiteral("Quotation revisions are immutable and cannot be replaced."));

    const QJsonObject object = revision.toJson();
    QJsonObject envelope{
        {QStringLiteral("revision"), object},
        {QStringLiteral("sha256"), digest(payloadBytes(object))}
    };
    QSaveFile file(path);
    if (!file.open(QIODevice::WriteOnly)) return fail(error, file.errorString());
    const QByteArray bytes = QJsonDocument(envelope).toJson(QJsonDocument::Indented);
    if (file.write(bytes) != bytes.size()) {
        file.cancelWriting();
        return fail(error, file.errorString());
    }
    if (!file.commit()) return fail(error, file.errorString());
    return true;
}

bool QuotationRevisionStore::loadRevision(const QString &organizationId,
                                           const QString &quotationId,
                                           int revisionNumber,
                                           QuotationRevision *revision,
                                           QString *error) const
{
    if (!revision) return fail(error, QStringLiteral("Quotation revision destination is null."));
    const QString path = filePathFor(organizationId, quotationId, revisionNumber);
    if (path.isEmpty()) return fail(error, QStringLiteral("Invalid quotation revision identifiers."));
    QFile file(path);
    if (!file.open(QIODevice::ReadOnly)) return fail(error, file.errorString());
    QJsonParseError parseError;
    const QJsonDocument envelope = QJsonDocument::fromJson(file.readAll(), &parseError);
    if (parseError.error != QJsonParseError::NoError || !envelope.isObject())
        return fail(error, QStringLiteral("Quotation revision file is invalid."));
    const QJsonObject root = envelope.object();
    const QJsonObject object = root.value(QStringLiteral("revision")).toObject();
    if (object.isEmpty() || root.value(QStringLiteral("sha256")).toString()
        != digest(payloadBytes(object)))
        return fail(error, QStringLiteral("Quotation revision integrity check failed."));
    QuotationRevision candidate;
    if (!QuotationRevision::fromJson(object, &candidate, error)) return false;
    if (candidate.organizationId != organizationId || candidate.quotationId != quotationId
        || candidate.revision != revisionNumber)
        return fail(error, QStringLiteral("Stored quotation revision identifiers do not match."));
    *revision = candidate;
    return true;
}

QVector<int> QuotationRevisionStore::revisions(const QString &organizationId,
                                                const QString &quotationId,
                                                QString *error) const
{
    QVector<int> result;
    if (organizationId.trimmed().isEmpty() || quotationId.trimmed().isEmpty()) {
        fail(error, QStringLiteral("Organization and quotation identifiers are required."));
        return result;
    }
    const QString directory = QFileInfo(filePathFor(organizationId, quotationId, 1)).absolutePath();
    QDir dir(directory);
    if (!dir.exists()) return result;
    const QFileInfoList files = dir.entryInfoList({QStringLiteral("*.json")}, QDir::Files,
                                                   QDir::Name);
    for (const QFileInfo &info : files) {
        bool ok = false;
        const int number = info.completeBaseName().toInt(&ok);
        if (ok && number > 0) result.append(number);
    }
    std::sort(result.begin(), result.end());
    return result;
}
} // namespace electrocad
