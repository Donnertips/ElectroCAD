/* SPDX-License-Identifier: GPL-2.0-or-later */
#include "identificationservice.h"

#include <iostream>

using namespace electrocad;

static int failures = 0;

static void expect(bool condition, const char *message)
{
    if (!condition) {
        std::cerr << "FAIL: " << message << '\n';
        ++failures;
    }
}

int main()
{
    IdentificationService ids;
    ids.setPrefix(QStringLiteral("breaker"), QStringLiteral("Q"));
    ids.setPrefix(QStringLiteral("cable"), QStringLiteral("C"));

    expect(ids.next(QStringLiteral("breaker")) == QStringLiteral("Q-001"), "first breaker");
    expect(ids.next(QStringLiteral("breaker")) == QStringLiteral("Q-002"), "second breaker");
    expect(ids.next(QStringLiteral("cable")) == QStringLiteral("C-001"), "independent counters");
    expect(ids.next(QStringLiteral("motor")) == QStringLiteral("MOTOR-001"), "default prefix");
    expect(ids.count(QStringLiteral("breaker")) == 2, "counter value");

    ids.reset();
    expect(ids.next(QStringLiteral("breaker")) == QStringLiteral("Q-001"), "reset restarts counters");

    if (failures == 0) {
        std::cout << "identification tests passed\n";
        return 0;
    }

    std::cerr << failures << " identification test(s) failed\n";
    return 1;
}
