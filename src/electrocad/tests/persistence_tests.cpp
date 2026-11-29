/* SPDX-License-Identifier: GPL-2.0-or-later */
#include "electricalmodel.h"

#include <QJsonDocument>
#include <QJsonObject>

#include <cstdlib>
#include <iostream>

using electrocad::ConnectionError;
using electrocad::ElectricalModel;
using electrocad::NetError;
using electrocad::TerminalRef;

namespace {
void require(bool condition, const char *message)
{
    if (!condition) {
        std::cerr << "FAIL: " << message << '\n';
        std::exit(EXIT_FAILURE);
    }
}
}

int main()
{
    ElectricalModel original;
    original.registerTerminal({"Q1", "1"});
    original.registerTerminal({"Q1", "2"});
    original.registerTerminal({"X1", "1"});
    original.registerTerminal({"X2", "1"});
    original.connect({"Q1", "1"}, {"X1", "1"});
    original.connect({"Q1", "2"}, {"X2", "1"});
    original.createNet("N-001");
    original.assignTerminalToNet({"Q1", "1"}, "N-001");
    original.assignTerminalToNet({"X1", "1"}, "N-001");

    // Round-trip: toJson -> fromJson -> equality.
    const QJsonObject json = original.toJson();
    bool ok = false;
    const ElectricalModel restored = ElectricalModel::fromJson(json, &ok);
    require(ok, "fromJson reports success");
    require(original == restored, "round-trip preserves model exactly");

    // Malformed JSON is rejected.
    QJsonObject bad;
    bad["terminals"] = "not-an-array";
    bool bad_ok = true;
    ElectricalModel::fromJson(bad, &bad_ok);
    require(!bad_ok, "malformed JSON is rejected");

    // Empty model round-trips too.
    ElectricalModel empty;
    const QJsonObject empty_json = empty.toJson();
    bool empty_ok = false;
    const ElectricalModel empty_restored = ElectricalModel::fromJson(empty_json, &empty_ok);
    require(empty_ok, "empty model round-trips");
    require(empty == empty_restored, "empty model round-trip preserves equality");

    return EXIT_SUCCESS;
}
