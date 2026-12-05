/* SPDX-License-Identifier: GPL-2.0-or-later */
#include <QtTest>

#include "topologycommandscope.h"

class TestEditorCommandBridge : public QObject
{
    Q_OBJECT

private slots:
    void immediateNotificationRefreshes();
    void commandCoalescesChanges();
    void nestedCommandsRefreshOnce();
    void unchangedCommandDoesNotRefresh();
};

void TestEditorCommandBridge::immediateNotificationRefreshes()
{
    int suspendCalls = 0;
    int refreshCalls = 0;

    electrocad::TopologyCommandScope scope(
        [&suspendCalls](bool) { ++suspendCalls; },
        [&refreshCalls]() { ++refreshCalls; });

    scope.notifyChanged();

    QCOMPARE(refreshCalls, 1);
    QCOMPARE(suspendCalls, 0);
}

void TestEditorCommandBridge::commandCoalescesChanges()
{
    int suspendCalls = 0;
    int refreshCalls = 0;

    electrocad::TopologyCommandScope scope(
        [&suspendCalls](bool) { ++suspendCalls; },
        [&refreshCalls]() { ++refreshCalls; });

    scope.begin();
    scope.notifyChanged();
    scope.notifyChanged();

    QCOMPARE(refreshCalls, 0);

    scope.end();

    QCOMPARE(refreshCalls, 1);
    QCOMPARE(suspendCalls, 2);
}

void TestEditorCommandBridge::nestedCommandsRefreshOnce()
{
    int refreshCalls = 0;

    electrocad::TopologyCommandScope scope(
        [](bool) {},
        [&refreshCalls]() { ++refreshCalls; });

    scope.begin();
    scope.begin();
    scope.notifyChanged();

    scope.end();
    QCOMPARE(refreshCalls, 0);

    scope.end();
    QCOMPARE(refreshCalls, 1);
}

void TestEditorCommandBridge::unchangedCommandDoesNotRefresh()
{
    int refreshCalls = 0;

    electrocad::TopologyCommandScope scope(
        [](bool) {},
        [&refreshCalls]() { ++refreshCalls; });

    scope.begin();
    scope.end();

    QCOMPARE(refreshCalls, 0);
}

QTEST_MAIN(TestEditorCommandBridge)
#include "editorcommandbridge_tests.moc"
