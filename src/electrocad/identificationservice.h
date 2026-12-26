/* SPDX-License-Identifier: GPL-2.0-or-later */
#pragma once

#include <QHash>
#include <QJsonObject>
#include <QString>

namespace electrocad {

class IdentificationService final {
public:
    void setPrefix(const QString &kind, const QString &prefix);
    QString prefix(const QString &kind) const;
    void setMinimumNextNumber(const QString &kind, int nextNumber);
    QString next(const QString &kind);
    int count(const QString &kind) const;
    void reset();

    // Serialize configured prefixes and allocated counters to versioned JSON.
    QJsonObject toJson() const;

    // Restore atomically. Invalid or unsupported state leaves this instance
    // unchanged so a damaged project block cannot partially reset numbering.
    bool restore(const QJsonObject &state);

private:
    QHash<QString, QString> prefixes_;
    QHash<QString, int> counters_;
};

} // namespace electrocad
