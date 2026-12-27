/* SPDX-License-Identifier: GPL-2.0-or-later */
#pragma once

#include "quotationrevision.h"

#include <QVector>

namespace electrocad {

// Append-only, organization-isolated store for immutable quotation revisions.
class QuotationRevisionStore
{
public:
    explicit QuotationRevisionStore(QString rootDirectory = QString());

    bool saveNewRevision(const QuotationRevision &revision, QString *error = nullptr) const;
    bool loadRevision(const QString &organizationId,
                      const QString &quotationId,
                      int revisionNumber,
                      QuotationRevision *revision,
                      QString *error = nullptr) const;
    QVector<int> revisions(const QString &organizationId,
                           const QString &quotationId,
                           QString *error = nullptr) const;
    QString filePathFor(const QString &organizationId,
                        const QString &quotationId,
                        int revisionNumber) const;

private:
    QString m_rootDirectory;
};

} // namespace electrocad
