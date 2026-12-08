/* SPDX-License-Identifier: GPL-2.0-or-later */
#pragma once

#include <QJsonDocument>
#include <QJsonObject>
#include <QString>

#include "circuitcatalog.h"

namespace electrocad {

class DesignReport final {
public:
    static QJsonObject circuitToJson(const CircuitEntry &entry);
    static QString circuitToMarkdown(const CircuitEntry &entry);
    static QJsonObject catalogToJson(const CircuitCatalog &catalog);
    static QString catalogToMarkdown(const CircuitCatalog &catalog);
    static QString toJsonText(const QJsonObject &json);
};

} // namespace electrocad
