/* SPDX-License-Identifier: GPL-2.0-or-later */
#include "electricalmodel.h"

#include <QJsonDocument>
#include <QJsonObject>
#include <QString>

#include <cassert>
#include <iostream>

using namespace electrocad;

namespace {

void testJsonStringRoundTrip()
{
    ElectricalModel model;
    const TerminalRef a{"component-a", "terminal-1"};
    const TerminalRef b{"component-b", "terminal-1"};
    const TerminalRef c{"component-c", "terminal-1"};

    assert(model.registerTerminal(a));
    assert(model.registerTerminal(b));
    assert(model.registerTerminal(c));
    assert(model.connect(a, b) == ConnectionError::None);
    assert(model.connect(b, c) == ConnectionError::None);
    assert(model.createNet("NET-1"));
    assert(model.assignTerminalToNet(a, "NET-1") == NetError::None);
    assert(model.assignTerminalToNet(b, "NET-1") == NetError::None);
    assert(model.assignTerminalToNet(c, "NET-1") == NetError::None);

    const QString json = QString::fromUtf8(
        QJsonDocument(model.toJson()).toJson(QJsonDocument::Compact));

    bool ok = false;
    const ElectricalModel restored =
        ElectricalModel::fromJsonString(json, &ok);

    assert(ok);
    assert(restored == model);
    assert(restored.hasTerminal(a));
    assert(restored.hasTerminal(b));
    assert(restored.hasTerminal(c));
    assert(restored.netForTerminal(a) != nullptr);
    assert(restored.netForTerminal(c) != nullptr);
}

void testVersionedAndLegacyDocuments()
{
    ElectricalModel model;
    const TerminalRef a{"component-a", "terminal-1"};
    assert(model.registerTerminal(a));

    QJsonObject versioned = model.toJson();
    assert(versioned.value("schema_version").toInt() == 1);

    bool ok = false;
    const ElectricalModel restored = ElectricalModel::fromJson(versioned, &ok);
    assert(ok);
    assert(restored == model);

    // Older projects without schema_version remain readable as version 1.
    versioned.remove("schema_version");
    const ElectricalModel legacy = ElectricalModel::fromJson(versioned, &ok);
    assert(ok);
    assert(legacy == model);

    versioned["schema_version"] = 99;
    const ElectricalModel unsupported = ElectricalModel::fromJson(versioned, &ok);
    assert(!ok);
    assert(unsupported == ElectricalModel{});
}

void testMalformedModelIsRejectedAtomically()
{
    ElectricalModel model;
    const TerminalRef a{"component-a", "terminal-1"};
    const TerminalRef b{"component-b", "terminal-1"};
    assert(model.registerTerminal(a));
    assert(model.registerTerminal(b));
    assert(model.connect(a, b) == ConnectionError::None);

    QJsonObject duplicateEdge = model.toJson();
    QJsonArray edges = duplicateEdge.value("connections").toArray();
    edges.append(edges.first());
    duplicateEdge["connections"] = edges;

    bool ok = true;
    const ElectricalModel duplicateRestored =
        ElectricalModel::fromJson(duplicateEdge, &ok);
    assert(!ok);
    assert(duplicateRestored == ElectricalModel{});

    QJsonObject wrongType = model.toJson();
    wrongType["connections"] = QStringLiteral("not-an-array");
    const ElectricalModel wrongTypeRestored =
        ElectricalModel::fromJson(wrongType, &ok);
    assert(!ok);
    assert(wrongTypeRestored == ElectricalModel{});

    QJsonObject malformedNet = model.toJson();
    QJsonArray nets;
    QJsonObject net;
    net["id"] = QStringLiteral("NET-1");
    net["terminals"] = QStringLiteral("not-an-array");
    nets.append(net);
    malformedNet["nets"] = nets;
    const ElectricalModel malformedNetRestored =
        ElectricalModel::fromJson(malformedNet, &ok);
    assert(!ok);
    assert(malformedNetRestored == ElectricalModel{});
}

void testMalformedJsonIsRejected()
{
    bool ok = true;
    const ElectricalModel restored =
        ElectricalModel::fromJsonString(QStringLiteral("not-json"), &ok);

    assert(!ok);
    assert(!restored.hasTerminal({"component-a", "terminal-1"}));
    assert(restored.connections().empty());
    assert(restored.nets().empty());
}

} // namespace

int main()
{
    testJsonStringRoundTrip();
    testVersionedAndLegacyDocuments();
    testMalformedModelIsRejectedAtomically();
    testMalformedJsonIsRejected();

    std::cout << "persistence integration tests passed\n";
    return 0;
}
