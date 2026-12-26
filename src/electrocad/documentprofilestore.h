/* SPDX-License-Identifier: GPL-2.0-or-later */
#pragma once

#include "documentprofile.h"

#include <QString>

namespace electrocad {

// Stores one independent, atomically-written profile per organization.
class DocumentProfileStore
{
public:
    explicit DocumentProfileStore(QString rootDirectory = QString());

    bool save(const CompanyDocumentProfile &profile, QString *error = nullptr) const;
    bool load(const QString &organizationId,
              CompanyDocumentProfile *profile,
              QString *error = nullptr) const;
    bool remove(const QString &organizationId, QString *error = nullptr) const;

    QString filePathForOrganization(const QString &organizationId) const;

private:
    QString m_rootDirectory;
};

} // namespace electrocad
