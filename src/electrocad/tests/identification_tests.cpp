/* SPDX-License-Identifier: GPL-2.0-or-later */
#include "identificationservice.h"

#include <iostream>\n#include <limits>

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
    expect(ids.prefix(QStringLiteral("circuit")) == QStringLiteral("C"), "default circuit prefix");
    expect(ids.prefix(QStringLiteral("protection")) == QStringLiteral("Q"), "default protection prefix");
    expect(ids.prefix(QStringLiteral("load")) == QStringLiteral("M"), "default load prefix");
    expect(ids.next(QStringLiteral("circuit")) == QStringLiteral("C-001"),
           "first circuit uses the standard prefix");
    expect(ids.next(QStringLiteral("protection")) == QStringLiteral("Q-001"),
           "first protection uses the standard prefix");
    expect(ids.next(QStringLiteral("load")) == QStringLiteral("M-001"),
           "first load uses the standard prefix");
    expect(ids.count(QStringLiteral("breaker")) == 2, "counter value");

    expect(ids.next(QString()).isEmpty(), "reject empty identifier kind");
    expect(ids.count(QString()) == 0, "empty kind has no counter");

    const QJsonObject savedState = ids.toJson();
    IdentificationService reopened;
    expect(reopened.restore(savedState), "restore valid persisted state");
    expect(reopened.count(QStringLiteral("breaker")) == 2, "restored breaker counter");
    expect(reopened.count(QStringLiteral("cable")) == 1, "restored cable counter");
    expect(reopened.next(QStringLiteral("breaker")) == QStringLiteral("Q-003"),
           "continue numbering after restore");
    reopened.setPrefix(QStringLiteral("breaker"), QStringLiteral("DJ"));
    expect(reopened.next(QStringLiteral("breaker")) == QStringLiteral("DJ-004"),
           "custom prefix preserves the existing counter");
    reopened.setMinimumNextNumber(QStringLiteral("breaker"), 20);
    expect(reopened.next(QStringLiteral("breaker")) == QStringLiteral("DJ-020"),
           "custom starting number advances the counter");
    reopened.setMinimumNextNumber(QStringLiteral("breaker"), 5);
    expect(reopened.next(QStringLiteral("breaker")) == QStringLiteral("DJ-021"),
           "custom starting number never rewinds an allocated counter");
    reopened.setMinimumNextNumber(QString(), 30);
    reopened.setMinimumNextNumber(QStringLiteral("breaker"), 0);
    expect(reopened.next(QStringLiteral("breaker")) == QStringLiteral("DJ-022"),
           "invalid starting numbers leave the counter unchanged");
    expect(reopened.next(QStringLiteral("cable")) == QStringLiteral("C-002"),
           "restore independent counter and prefix");
    expect(reopened.next(QStringLiteral("motor")) == QStringLiteral("MOTOR-002"),
           "restore generated default prefix");

    const QJsonObject beforeInvalidRestore = reopened.toJson();
    QJsonObject invalid = savedState;
    invalid.insert(QStringLiteral("schema_version"), 2);
    expect(!reopened.restore(invalid), "reject unsupported schema version");
    expect(reopened.toJson() == beforeInvalidRestore,
           "unsupported version leaves current state unchanged");

    invalid = savedState;
    QJsonObject invalidCounters = invalid.value(QStringLiteral("counters")).toObject();
    invalidCounters.insert(QStringLiteral("breaker"), -1);
    invalid.insert(QStringLiteral("counters"), invalidCounters);
    expect(!reopened.restore(invalid), "reject negative counter");
    expect(reopened.toJson() == beforeInvalidRestore,
           "invalid counter restore is atomic");

    ids.reset();
    expect(ids.next(QStringLiteral("breaker")) == QStringLiteral("Q-001"),
           "reset restarts counters and preserves prefixes");

    IdentificationService boundary;
    boundary.setPrefix(QStringLiteral("circuit"), QStringLiteral("C"));
    boundary.setMinimumNextNumber(QStringLiteral("circuit"),
                                  std::numeric_limits<int>::max());
    expect(boundary.next(QStringLiteral("circuit"))
               == QStringLiteral("C-2147483647"),
           "maximum supported identifier number is allocated exactly once");
    expect(boundary.next(QStringLiteral("circuit")).isEmpty(),
           "counter overflow never wraps or reuses an identifier");
    expect(boundary.count(QStringLiteral("circuit"))
               == std::numeric_limits<int>::max(),
           "counter remains saturated after overflow");

    if (failures == 0) {
        std::cout << "identification tests passed\n";
        return 0;
    }

    std::cerr << failures << " identification test(s) failed\n";
    return 1;
}
