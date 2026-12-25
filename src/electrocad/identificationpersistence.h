/* SPDX-License-Identifier: GPL-2.0-or-later */
#pragma once

#include "identificationservice.h"

class QETProject;

namespace electrocad {

class IdentificationPersistence final {
public:
    enum class Status {
        NotFound,
        Restored,
        Invalid
    };

    // Reads the project-wide identifier state. Invalid or duplicate blocks
    // are reported without changing the destination service.
    static Status load(QETProject &project, IdentificationService *service);

    // Replaces only ElectroCAD's project-owned identifier block and preserves
    // all other project-level foreign blocks.
    static bool store(QETProject &project, const IdentificationService &service);
};

} // namespace electrocad
