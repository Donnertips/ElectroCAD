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

    // Validates persisted state without creating a project session or changing
    // an otherwise untouched legacy project's serialized XML.
    static bool validateProject(QETProject &project, QString *error = nullptr);

    // Replaces only ElectroCAD's project-owned identifier block and preserves
    // all other project-level foreign blocks.
    static bool store(QETProject &project, const IdentificationService &service);

    // Returns the project-lifetime service, restoring it from the project on
    // first access. A corrupt persisted block returns nullptr and an error.
    static IdentificationService *serviceForProject(QETProject &project, QString *error = nullptr);

    // Persists an existing project-lifetime service before the project is saved.
    // Projects that never used identifier allocation have nothing to write.
    static bool storeForProject(QETProject &project, QString *error = nullptr);
};

} // namespace electrocad
