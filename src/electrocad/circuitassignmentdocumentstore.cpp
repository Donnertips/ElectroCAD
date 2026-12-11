/* SPDX-License-Identifier: GPL-2.0-or-later */
#include "circuitassignmentdocumentstore.h"

#include "circuitassignmentstore.h"

#include "dataBase/projectdatabase.h"
#include "diagram.h"
#include "qetproject.h"

#include <QDomDocument>
#include <QXmlStreamReader>

namespace electrocad {
namespace {

const QString kAssignmentsTag = QStringLiteral("electrocad-circuit-assignments");

QString ownerFor(Diagram *diagram)
{
    return diagram->uuid().toString();
}

bool isAssignmentsBlock(const QString &xml)
{
    // Recognise the owned block even if its XML is truncated or malformed.
    // Otherwise a damaged block could be mistaken for an unrelated extension
    // and silently preserved alongside a new, apparently valid copy.
    QXmlStreamReader reader(xml);
    while (!reader.atEnd()) {
        reader.readNext();
        if (reader.isStartElement()) {
            return reader.name().toString() == kAssignmentsTag;
        }
    }
    return false;
}

} // namespace

bool CircuitAssignmentDocumentStore::save(
    Diagram *diagram, const QVector<CircuitAssignment> &assignments)
{
    if (!diagram || !diagram->project() || !diagram->project()->dataBase()) {
        return false;
    }

    QDomDocument document;
    QDomElement root = document.createElement(kAssignmentsTag);
    root.appendChild(document.createTextNode(CircuitAssignmentStore::toJsonString(assignments)));
    document.appendChild(root);

    const QString owner = ownerFor(diagram);
    QStringList blocks;
    const QStringList existing = diagram->project()->dataBase()->foreignBlocks(owner);
    bool foundAssignments = false;
    for (const QString &block : existing) {
        if (!isAssignmentsBlock(block)) {
            blocks.append(block);
            continue;
        }
        if (foundAssignments) {
            return false;
        }
        foundAssignments = true;
        QDomDocument storedDocument;
        if (!storedDocument.setContent(block)) {
            return false;
        }
        bool storedDataOk = false;
        CircuitAssignmentStore::fromJsonString(
            storedDocument.documentElement().text(), &storedDataOk);
        if (!storedDataOk) {
            return false;
        }
    }
    blocks.append(document.toString(-1));
    diagram->project()->dataBase()->storeForeignBlocks(owner, blocks);
    diagram->project()->setModified(true);
    return true;
}

QVector<CircuitAssignment> CircuitAssignmentDocumentStore::load(
    Diagram *diagram, bool *ok)
{
    if (ok) {
        *ok = false;
    }
    if (!diagram || !diagram->project() || !diagram->project()->dataBase()) {
        return {};
    }

    const QStringList blocks =
        diagram->project()->dataBase()->foreignBlocks(ownerFor(diagram));
    bool found = false;
    QVector<CircuitAssignment> assignments;
    for (const QString &block : blocks) {
        if (!isAssignmentsBlock(block)) {
            continue;
        }
        if (found) {
            return {};
        }
        found = true;
        QDomDocument document;
        if (!document.setContent(block)) {
            return {};
        }
        bool parsedOk = false;
        assignments = CircuitAssignmentStore::fromJsonString(
            document.documentElement().text(), &parsedOk);
        if (!parsedOk) {
            return {};
        }
    }

    if (ok) {
        *ok = true;
    }
    return assignments;
}

} // namespace electrocad
