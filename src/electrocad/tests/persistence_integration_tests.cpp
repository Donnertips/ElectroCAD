/* SPDX-License-Identifier: GPL-2.0-or-later */
#ifdef NDEBUG
#undef NDEBUG
#endif

#include "electricalmodel.h"

#include <QJsonDocument>
#include <QJsonObject>
#include <QJsonArray>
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

    const QJsonObject serialized = model.toJson();
    assert(serialized["schema_version"].toInt() == 1);
    const QString json = QString::fromUtf8(
        QJsonDocument(serialized).toJson(QJsonDocument::Compact));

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

void testLegacyUnversionedJsonRemainsReadable()
{
    ElectricalModel original;
    const TerminalRef a{"legacy-component", "legacy-terminal"};
    assert(original.registerTerminal(a));

    QJsonObject legacy = original.toJson();
    legacy.remove("schema_version");

    bool ok = false;
    const ElectricalModel restored = ElectricalModel::fromJson(legacy, &ok);
    assert(ok);
    assert(restored == original);
}

void testUnsupportedSchemaVersionIsRejected()
{
    QJsonObject json;
    json["schema_version"] = 99;
    json["terminals"] = QJsonArray{};

    bool ok = true;
    const ElectricalModel restored = ElectricalModel::fromJson(json, &ok);
    assert(!ok);
    assert(restored == ElectricalModel{});
}

void testMalformedModelStructuresAreRejected()
{
    QJsonObject wrongArrayType;
    wrongArrayType["terminals"] = QStringLiteral("not-an-array");
    bool ok = true;
    assert(ElectricalModel::fromJson(wrongArrayType, &ok) == ElectricalModel{});
    assert(!ok);

    QJsonObject wrongTerminal;
    wrongTerminal["terminals"] = QJsonArray{QJsonObject{
        {"component_id", 42},
        {"terminal_id", QStringLiteral("T1")}
    }};
    ok = true;
    assert(ElectricalModel::fromJson(wrongTerminal, &ok) == ElectricalModel{});
    assert(!ok);

    QJsonObject duplicateConnection;
    duplicateConnection["terminals"] = QJsonArray{
        QJsonObject{{"component_id", "A"}, {"terminal_id", "1"}},
        QJsonObject{{"component_id", "B"}, {"terminal_id", "1"}}
    };
    const QJsonObject edge{
        {"from_component", "A"}, {"from_terminal", "1"},
        {"to_component", "B"}, {"to_terminal", "1"}
    };
    duplicateConnection["connections"] = QJsonArray{edge, edge};
    ok = true;
    assert(ElectricalModel::fromJson(duplicateConnection, &ok) == ElectricalModel{});
    assert(!ok);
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

    QJsonObject fractionalVersion = model.toJson();
    fractionalVersion["schema_version"] = 1.5;
    const ElectricalModel fractionalRestored =
        ElectricalModel::fromJson(fractionalVersion, &ok);
    assert(!ok);
    assert(fractionalRestored == ElectricalModel{});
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
    testMalformedJsonIsRejected();
    testLegacyUnversionedJsonRemainsReadable();
    testUnsupportedSchemaVersionIsRejected();
    testMalformedModelStructuresAreRejected();
    testMalformedModelIsRejectedAtomically();

    std::cout << "persistence integration tests passed\n";
    return 0;
}
