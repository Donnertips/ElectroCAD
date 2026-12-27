/* SPDX-License-Identifier: GPL-2.0-or-later */
#pragma once

#include <QJsonObject>
#include <QString>

namespace electrocad {

// Frozen inputs used to produce one issued document. Later profile/template edits
// must create a new snapshot rather than mutate this record.
struct DocumentSnapshot {
    static constexpr int CurrentSchemaVersion = 1;

    QString documentId;
    QString organizationId;
    QString documentType;
    QString templateId;
    int templateRevision = 1;
    QString createdAtUtc;
    QString sourceRevision;
    QJsonObject companyProfile;
    QJsonObject templateProfile;
    QJsonObject content;

    bool isValid(QString *error = nullptr) const;
    QJsonObject toJson() const;
    static bool fromJson(const QJsonObject &json,
                         DocumentSnapshot *snapshot,
                         QString *error = nullptr);
};

} // namespace electrocad
