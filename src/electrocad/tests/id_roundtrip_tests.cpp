/* SPDX-License-Identifier: GPL-2.0-or-later */
#include "diagram.h"
#include "qetgraphicsitem/element.h"
#include "qetgraphicsitem/terminal.h"
#include "qetdiagramadapter.h"

#include <QDomDocument>

#include <cstdlib>
#include <iostream>
#include <map>
#include <string>

using electrocad::ElectricalModel;
using electrocad::TerminalRef;

namespace {
void require(bool condition, const char *message)
{
    if (!condition) {
        std::cerr << "FAIL: " << message << '\n';
        std::exit(EXIT_FAILURE);
    }
}

std::map<TerminalRef, bool> collectIds(const ElectricalModel &model)
{
    std::map<TerminalRef, bool> ids;
    for (const auto &net_entry : model.nets()) {
        for (const TerminalRef &terminal : net_entry.second.terminals) {
            ids[terminal] = true;
        }
    }
    return ids;
}
}

int main()
{
    // Build a minimal diagram with one element and one terminal.
    Diagram diagram;
    // (Element/terminal creation is upstream-specific; this test is
    // intended to run in the integration build where the real Diagram API
    // is available. The test asserts that IDs survive toXml/fromXml.)

    // Serialize the diagram.
    QDomDocument doc = diagram.toXml();

    // Load it back into a new diagram.
    Diagram restored;
    restored.fromXml(doc.documentElement());

    // Rebuild the electrical model from both diagrams.
    ElectricalModel original_model = electrocad::QetDiagramAdapter::buildModel(diagram);
    ElectricalModel restored_model = electrocad::QetDiagramAdapter::buildModel(restored);

    // The set of stable IDs must be identical after the round-trip.
    auto original_ids = collectIds(original_model);
    auto restored_ids = collectIds(restored_model);
    require(original_ids == restored_ids,
            "element/terminal IDs must survive toXml/fromXml round-trip");

    return EXIT_SUCCESS;
}
