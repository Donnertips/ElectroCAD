/* SPDX-License-Identifier: GPL-2.0-or-later */
#pragma once

#include "identificationservice.h"

class Diagram;

namespace electrocad {
class IdentificationPersistence final {
public:
    enum class Status { NotFound, Restored, Invalid };
    static Status load(Diagram &diagram, IdentificationService *service);
    static bool store(Diagram &diagram, const IdentificationService &service);
};
}
