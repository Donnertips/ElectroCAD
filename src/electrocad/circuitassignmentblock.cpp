/* SPDX-License-Identifier: GPL-2.0-or-later */
#include "circuitassignmentblock.h"

#include "circuitassignmentstore.h"

#include <QXmlStreamReader>
#include <QXmlStreamWriter>

namespace electrocad {

namespace {

const QString kTag = QStringLiteral("electrocad-circuits");

} // namespace

QString CircuitAssignmentBlock::toBlock(const QVector<CircuitAssignment> &assignments)
{
    QString block;
    QXmlStreamWriter writer(&block);
    writer.writeStartElement(kTag);
    writer.writeCharacters(CircuitAssignmentStore::toJsonString(assignments));
    writer.writeEndElement();
    return block;
}

bool CircuitAssignmentBlock::isBlock(const QString &block)
{
    QXmlStreamReader reader(block);
    if (!reader.readNextStartElement()) {
        return false;
    }
    return reader.name() == kTag;
}

CircuitAssignmentBlock::Status CircuitAssignmentBlock::restore(
    const QStringList &blocks, QVector<CircuitAssignment> *assignments)
{
    bool found = false;
    QVector<CircuitAssignment> restoredAssignments;

    for (const QString &block : blocks) {
        if (!isBlock(block)) {
            continue;
        }

        // A folio must have exactly one authoritative assignment block.
        // Silently choosing the first would make recovery depend on block
        // order and could hide conflicting or duplicated persisted state.
        if (found) {
            return Status::Invalid;
        }
        found = true;

        QXmlStreamReader reader(block);
        if (!reader.readNextStartElement() || reader.name() != kTag) {
            return Status::Invalid;
        }
        const QString text = reader.readElementText();
        if (reader.hasError()) {
            return Status::Invalid;
        }

        // readElementText() stops at the closing tag. Consume the remainder
        // so trailing garbage or a second root element cannot be ignored.
        while (!reader.atEnd()) {
            reader.readNext();
        }
        if (reader.hasError()) {
            return Status::Invalid;
        }

        bool ok = false;
        restoredAssignments =
            CircuitAssignmentStore::fromJsonString(text, &ok);
        if (!ok) {
            return Status::Invalid;
        }
    }

    if (!found) {
        return Status::NotFound;
    }

    if (assignments) {
        *assignments = restoredAssignments;
    }
    return Status::Restored;
}

QStringList CircuitAssignmentBlock::replace(
    const QStringList &blocks, const QVector<CircuitAssignment> &assignments)
{
    QStringList result;
    for (const QString &block : blocks) {
        if (!isBlock(block)) {
            result.append(block);
        }
    }

    if (!assignments.isEmpty()) {
        result.append(toBlock(assignments));
    }
    return result;
}

} // namespace electrocad
