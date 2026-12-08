/* SPDX-License-Identifier: GPL-2.0-or-later */
#include "identificationservice.h"

namespace electrocad {

void IdentificationService::setPrefix(const QString &kind, const QString &prefix)
{
    prefixes_.insert(kind, prefix);
}

QString IdentificationService::next(const QString &kind)
{
    if (!prefixes_.contains(kind)) {
        prefixes_.insert(kind, kind.toUpper());
    }

    const int value = counters_.value(kind, 0) + 1;
    counters_.insert(kind, value);

    return QStringLiteral("%1-%2")
        .arg(prefixes_.value(kind))
        .arg(value, 3, 10, QLatin1Char('0'));
}

int IdentificationService::count(const QString &kind) const
{
    return counters_.value(kind, 0);
}

void IdentificationService::reset()
{
    counters_.clear();
}

} // namespace electrocad
