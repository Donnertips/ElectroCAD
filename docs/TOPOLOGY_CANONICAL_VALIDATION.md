# Topology and canonical model validation

This record documents two complementary regression tests integrated into the
ElectroCAD/QElectroTech Windows x64 test workflow.

## Branched conductor topology and native undo

PR #173 adds the upstream regression
`branchingConductorGraphSplitsAndRejoinsThroughNativeUndoStack()` and applies
patch `0030-electrocad-branched-topology-undo-test.patch` in CI.

The test builds a real QET diagram with three elements and two explicit
conductors sharing one source terminal. It verifies that the projection contains
one three-terminal net, removes one branch through the editor command bridge,
and verifies that the remaining branch is represented as a two-terminal net.
Native `Diagram::undoStack()` undo and redo restore the expected graph sizes
and preserve the stable identities of the remaining conductor endpoints.

The PR Windows x64 workflow (run `53284893511`) passed. The workflow explicitly
applies patch 0030 and checks that the test is present before running CTest.

## Canonical serialization independent of insertion order

PR #174 adds
`testEquivalentGraphInsertionOrdersSerializeIdentically()` to the
ElectroCAD electrical model tests.

Two models are built with the same terminal set and graph, but connections are
inserted in opposite order and orientation, and net members are assigned in
opposite order. The test verifies model equality and byte-for-byte identical
canonical JSON output.

The PR Windows x64 workflow (run `53284946723`) passed, as did the pinned QET
element inventory workflow (run `53284946457`).

## Scope and remaining work

These tests validate the specific branched-graph edit/undo scenario and
canonical serialization for equivalent model insertion orders. They do not
prove every synchronization lifecycle, every external native QET edit, project
migration compatibility, electrical potential semantics, device-internal
continuity, conductor numbering, cross-references, or the final multifilar and
unifilar editing experience. Those acceptance criteria remain open in the
Phase 1 roadmap and related issues.
