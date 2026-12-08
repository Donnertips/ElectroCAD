/* SPDX-License-Identifier: GPL-2.0-or-later */
#pragma once

#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>
#include <QString>
#include <QStringList>
#include <QVector>

#include "circuitdesign.h"
#include "identificationservice.h"

namespace electrocad {

struct CircuitEntry {
    QString id;
    CircuitDesign design;
    CircuitDesignResult result;
};

class CircuitCatalog final {
public:
    bool add(const QString &id, const CircuitDesign &design);
    QString addGenerated(const QString &kind,
                         const CircuitDesign &design,
                         IdentificationService &identifiers);
    bool update(const QString &id, const CircuitDesign &design);
    bool remove(const QString &id);
    void clear();

    bool contains(const QString &id) const;
    const CircuitEntry *entry(const QString &id) const;
    const QVector<CircuitEntry> &entries() const noexcept;

    static QStringList validate(const CircuitDesign &design);
    static CircuitEntry evaluate(const QString &id, const CircuitDesign &design);

    QJsonObject toJson() const;
    static CircuitCatalog fromJson(const QJsonObject &json, bool *ok = nullptr);
    static CircuitCatalog fromJsonString(const QString &text, bool *ok = nullptr);

private:
    QVector<CircuitEntry> entries_;
};

} // namespace electrocad
