# Scenario 2 Tacview Entity Matching Implementation Plan

> **For agentic workers:** REQUIRED SUB-SKILL: Use superpowers:subagent-driven-development (recommended) or superpowers:executing-plans to implement this plan task-by-task. Steps use checkbox (`- [ ]`) syntax for tracking.

**Goal:** Display all Scenario 2 entities with a suitable Tacview type and shape while keeping the incoming instance name visible and preserving previous scenario behavior.

**Architecture:** Add a bridge-local pure matcher that recognizes the stable equipment portion of Scenario 2 instance names. Integrate its optional profile into metadata construction so only matched names override type and shape, while all unmatched metadata continues through the current path.

**Tech Stack:** Node.js ES modules, Node test runner, Tacview ACMI 2.2 fields.

---

### Task 1: Scenario Instance Profile Matcher

**Files:**
- Create: `LaViCDeploy/tools/tacview-bridge/src/scenario-instance-profile.js`
- Create: `LaViCDeploy/tools/tacview-bridge/tests/scenario-instance-profile.test.js`

- [ ] **Step 1: Write failing profile tests**

Add table-driven tests for the 16 equipment families. Assert the returned `type`
and `shape`, including child names such as `红方-J16-01-鹰击91-02` and
`红方-UAV4-FT7B-04` so weapons take priority over their parent-aircraft tokens.

- [ ] **Step 2: Run the focused test and verify RED**

Run: `node --test ./tests/scenario-instance-profile.test.js`

Expected: FAIL because `scenario-instance-profile.js` does not exist.

- [ ] **Step 3: Implement the minimal matcher**

Export `matchScenarioInstanceProfile(instanceName)`. Normalize whitespace and
dash variants, then evaluate specific weapon patterns before aircraft and ground
patterns. Return `null` for unmatched names. Use only Tacview shapes already
used by the bridge:

```js
{
  type: 'Weapon+Missile',
  shape: 'Missile.AGM-65.obj'
}
```

Equivalent profiles use `Bomb.GBU-12.obj`, `FixedWing.Su-30.obj`,
`FixedWing.MQ-9.obj`, `FixedWing.J-10.obj`, `Vehicle.Truck.BM-21.obj`,
`Vehicle.Car.Humvee.obj`, `Vehicle.APC.BTR-80.obj`, or the building type with no
explicit shape.

- [ ] **Step 4: Run the focused test and verify GREEN**

Run: `node --test ./tests/scenario-instance-profile.test.js`

Expected: all scenario profile tests pass.

### Task 2: Metadata Integration And Display Name Preservation

**Files:**
- Modify: `LaViCDeploy/tools/tacview-bridge/src/index.js`
- Modify: `LaViCDeploy/tools/tacview-bridge/tests/scenario-instance-profile.test.js`

- [ ] **Step 1: Add failing metadata-selection tests**

Add tests for `selectScenarioInstanceMetadata(value, fallback)` asserting that a
matched object uses `instanceName` as both logical name and display label, while
the profile changes only `type` and `shape`. Add an unmatched legacy object case
that returns the supplied fallback unchanged.

- [ ] **Step 2: Run the focused test and verify RED**

Run: `node --test ./tests/scenario-instance-profile.test.js`

Expected: FAIL because metadata selection is not implemented.

- [ ] **Step 3: Implement and connect metadata selection**

Add `selectScenarioInstanceMetadata` to the helper. In
`EntityMetadataIndex.fromObject`, pass `value.instanceName` through the helper
and use its result only when present:

```js
const selected = selectScenarioInstanceMetadata(value, {
  name: metadataName(value),
  label: metadataLabel(value),
  type: metadataType(value),
  shape: metadataShape(value)
});
```

Keep side, color, coalition, attitude, altitude, interpolation, attachment,
sensing-domain, and intelligence-target code unchanged.

- [ ] **Step 4: Run focused and existing tests**

Run: `npm test`

Expected: all tests pass, including existing J-16 naming and sensing-domain
tests.

### Task 3: Verification

**Files:**
- Verify only; no production files added in this task.

- [ ] **Step 1: Run syntax validation**

Run: `npm run check`

Expected: exit code 0.

- [ ] **Step 2: Run diff checks**

Run: `git diff --check -- LaViCDeploy/tools/tacview-bridge`

Expected: no whitespace errors.

- [ ] **Step 3: Review scope**

Confirm the change set contains only Tacview bridge documentation, matcher,
tests, and the narrow metadata integration in `src/index.js`. Present the files
and rationale for human approval before any commit, as required by repository
policy.
