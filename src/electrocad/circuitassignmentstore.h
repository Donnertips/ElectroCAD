/* SPDX-License-Identifier: GPL-2.0-or-later */
#pragma once

#include "circuitassignment.h"

#include <QJsonObject>
#include <QString>
#include <QVector>

namespace electrocad {

class CircuitAssignmentStore final {
public:
    static constexpr int kSchemaVersion = 2;

    static QJsonObject toJson(const QVector<CircuitAssignment> &assignments);
    static QVector<CircuitAssignment> fromJson(const QJsonObject &json,
                                               bool *ok = nullptr);
    static QString toJsonString(const QVector<CircuitAssignment> &assignments);
    static QVector<CircuitAssignment> fromJsonString(const QString &text,
                                                     bool *ok = nullptr);
    static bool saveToFile(const QString &path,
                           const QVector<CircuitAssignment> &assignments);
    static QVector<CircuitAssignment> loadFromFile(const QString &path,
                                                   bool *ok = nullptr);
};

} // namespace electrocad
