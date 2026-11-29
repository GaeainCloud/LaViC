import test from 'node:test';
import assert from 'node:assert/strict';

import {
  buildSnapshotMetadataIds,
  collectUniqueSnapshotAliases,
  combineMetadataSources
} from '../src/metadata-source.js';

test('keeps simulation and instance-tree metadata in separate source boundaries', () => {
  const simulation = { runningPatterns: [{ agentName: 'Scenario 2 Red EW UAV' }] };
  const instanceTree = [{ agentId: '233916261297672230', instanceName: '红方-UAV1-电子侦察压制' }];

  assert.deepEqual(combineMetadataSources(simulation, instanceTree), [simulation, instanceTree]);
});

test('returns the available metadata source when the other source is absent', () => {
  const simulation = { runningPatterns: [] };
  const instanceTree = [{ agentId: '1', instanceName: 'Red-UAV1' }];

  assert.deepEqual(combineMetadataSources(simulation, null), [simulation]);
  assert.deepEqual(combineMetadataSources(null, instanceTree), [instanceTree]);
  assert.deepEqual(combineMetadataSources(null, null), []);
});

test('does not link separate snapshot entities through shared type aliases', () => {
  const objects = [
    {
      id: 'uav-3',
      agentId: '233927096948609037',
      agentKey: 'shared-strike-uav-key',
      instanceName: '红方-UAV3-攻击无人机',
      agentName: '场景二-红方-察打一体攻击无人机'
    },
    {
      id: 'uav-4',
      agentId: '233927097024761894',
      agentKey: 'shared-strike-uav-key',
      instanceName: '红方-UAV4-攻击无人机',
      agentName: '场景二-红方-察打一体攻击无人机'
    }
  ];
  const uniqueAliases = collectUniqueSnapshotAliases(objects);

  assert.deepEqual(buildSnapshotMetadataIds(objects[0], objects[0].id, uniqueAliases), [
    'uav-3',
    '233927096948609037',
    '红方-UAV3-攻击无人机'
  ]);
  assert.deepEqual(buildSnapshotMetadataIds(objects[1], objects[1].id, uniqueAliases), [
    'uav-4',
    '233927097024761894',
    '红方-UAV4-攻击无人机'
  ]);
});
