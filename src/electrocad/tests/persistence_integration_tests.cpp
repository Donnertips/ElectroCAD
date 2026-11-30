/* SPDX-License-Identifier: GPL-2.0-or-later */
#include "electricalmodel.h"
#include "qetdiagramadapter.h"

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
        QetDiagramAdapter::importModelJson(json, &ok);

    assert(ok);
    assert(restored == model);
    assert(restored.hasTerminal(a));
    assert(restored.hasTerminal(b));
    assert(restored.hasTerminal(c));
    assert(restored.netForTerminal(a) != nullptr);
    assert(restored.netForTerminal(c) != nullptr);
}

void testMalformedJsonIsRejected()
{
    bool ok = true;
    const ElectricalModel restored =
        QetDiagramAdapter::importModelJson(QStringLiteral("not-json"), &ok);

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

    std::cout << "persistence integration tests passed\n";
    return 0;
}
