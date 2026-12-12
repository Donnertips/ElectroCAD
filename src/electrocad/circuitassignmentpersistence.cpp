/* SPDX-License-Identifier: GPL-2.0-or-later */
#include "circuitassignmentpersistence.h"

#include "diagram.h"
#include "dataBase/projectdatabase.h"
#include "qetproject.h"

namespace electrocad {

CircuitAssignmentBlock::Status CircuitAssignmentPersistence::load(
    Diagram &diagram, QVector<CircuitAssignment> *assignments)
{
    if (!diagram.project() || !diagram.project()->dataBase()) {
        return CircuitAssignmentBlock::Status::NotFound;
    }

    const QStringList blocks =
        diagram.project()->dataBase()->foreignBlocks(diagram.uuid().toString());
    return CircuitAssignmentBlock::restore(blocks, assignments);
}

bool CircuitAssignmentPersistence::store(
    Diagram &diagram, const QVector<CircuitAssignment> &assignments)
{
    if (!diagram.project() || !diagram.project()->dataBase()) {
        return false;
    }

    projectDataBase *dataBase = diagram.project()->dataBase();
    const QString owner = diagram.uuid().toString();
    const QStringList blocks = dataBase->foreignBlocks(owner);

    if (CircuitAssignmentBlock::restore(blocks, nullptr)
        == CircuitAssignmentBlock::Status::Invalid) {
        return false;
    }

    dataBase->storeForeignBlocks(
        owner, CircuitAssignmentBlock::replace(blocks, assignments));
    return true;
}

} // namespace electrocad
