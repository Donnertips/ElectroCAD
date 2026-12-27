/* SPDX-License-Identifier: GPL-2.0-or-later */
#pragma once

#include "documentsnapshot.h"

#include <QString>

namespace electrocad {

// Append-only store: an issued document ID can be written once and never replaced.
class DocumentSnapshotStore
{
public:
    explicit DocumentSnapshotStore(QString rootDirectory = QString());

    bool saveNew(const DocumentSnapshot &snapshot, QString *error = nullptr) const;
    bool load(const QString &organizationId,
              const QString &documentId,
              DocumentSnapshot *snapshot,
              QString *error = nullptr) const;
    QString filePathFor(const QString &organizationId, const QString &documentId) const;

private:
    QString m_rootDirectory;
};

} // namespace electrocad
