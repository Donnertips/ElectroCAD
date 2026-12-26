/* SPDX-License-Identifier: GPL-2.0-or-later */
#include "identificationservice.h"

#include <QJsonValue>

#include <limits>
#include <utility>

namespace electrocad {

void IdentificationService::setPrefix(const QString &kind, const QString &prefix)
{
    if (kind.isEmpty()) {
        return;
    }
    prefixes_.insert(kind, prefix);
}

QString IdentificationService::prefix(const QString &kind) const
{
    if (kind.isEmpty()) {
        return {};
    }
    if (prefixes_.contains(kind)) {
        return prefixes_.value(kind);
    }
    if (kind == QStringLiteral("circuit")) return QStringLiteral("C");
    if (kind == QStringLiteral("protection")) return QStringLiteral("Q");
    if (kind == QStringLiteral("load")) return QStringLiteral("M");
    return kind.toUpper();
}

QString IdentificationService::next(const QString &kind)
{
    if (kind.isEmpty()) {
        return {};
    }
    if (!prefixes_.contains(kind)) {
        prefixes_.insert(kind, prefix(kind));
    }

    const int current = counters_.value(kind, 0);
    if (current == std::numeric_limits<int>::max()) {
        return {};
    }

    const int value = current + 1;
    counters_.insert(kind, value);

    return QStringLiteral("%1-%2")
        .arg(prefixes_.value(kind))
        .arg(value, 3, 10, QLatin1Char('0'));
}

void IdentificationService::setMinimumNextNumber(const QString &kind, int nextNumber)
{
    if (kind.isEmpty() || nextNumber < 1) {
        return;
    }
    const int minimumCounter = nextNumber - 1;
    if (counters_.value(kind, 0) < minimumCounter) {
        counters_.insert(kind, minimumCounter);
    }
}

int IdentificationService::count(const QString &kind) const
{
    return kind.isEmpty() ? 0 : counters_.value(kind, 0);
}

void IdentificationService::reset()
{
    counters_.clear();
}

QJsonObject IdentificationService::toJson() const
{
    QJsonObject prefixes;
    for (auto it = prefixes_.cbegin(); it != prefixes_.cend(); ++it) {
        prefixes.insert(it.key(), it.value());
    }

    QJsonObject counters;
    for (auto it = counters_.cbegin(); it != counters_.cend(); ++it) {
        counters.insert(it.key(), it.value());
    }

    QJsonObject state;
    state.insert(QStringLiteral("schema_version"), 1);
    state.insert(QStringLiteral("prefixes"), prefixes);
    state.insert(QStringLiteral("counters"), counters);
    return state;
}

bool IdentificationService::restore(const QJsonObject &state)
{
    const QJsonValue version = state.value(QStringLiteral("schema_version"));
    const QJsonValue prefixesValue = state.value(QStringLiteral("prefixes"));
    const QJsonValue countersValue = state.value(QStringLiteral("counters"));

    if (!version.isDouble() || version.toDouble() != 1.0
        || !prefixesValue.isObject() || !countersValue.isObject()) {
        return false;
    }

    QHash<QString, QString> restoredPrefixes;
    const QJsonObject prefixes = prefixesValue.toObject();
    for (auto it = prefixes.constBegin(); it != prefixes.constEnd(); ++it) {
        if (it.key().isEmpty() || !it.value().isString()) {
            return false;
        }
        restoredPrefixes.insert(it.key(), it.value().toString());
    }

    QHash<QString, int> restoredCounters;
    const QJsonObject counters = countersValue.toObject();
    for (auto it = counters.constBegin(); it != counters.constEnd(); ++it) {
        const QJsonValue value = it.value();
        if (it.key().isEmpty() || !value.isDouble()
            || value.toDouble() < 0
            || value.toDouble() > std::numeric_limits<int>::max()
            || value.toDouble() != static_cast<double>(value.toInt(-1))) {
            return false;
        }
        restoredCounters.insert(it.key(), value.toInt());
    }

    // Commit only after the complete document has passed validation.
    prefixes_ = std::move(restoredPrefixes);
    counters_ = std::move(restoredCounters);
    return true;
}

} // namespace electrocad
