import test from 'node:test';
import assert from 'node:assert/strict';
import { readFileSync } from 'node:fs';
import { fileURLToPath } from 'node:url';

import {
  addSensingDomainOwnerAliases,
  buildSensingDomainControlFields,
  buildSensingDomainVisualIdentity,
  buildSensingDomainPositionMap,
  buildSensingDomainUpdateFields,
  claimSensingDomainPropertyRefresh,
  findSensingDomainOwnerPosition,
  selectSensingDomainOwnerId,
  shouldEmitSensingDomainProperties,
  shouldIncludeInitialDomainVisibility,
  shouldRefreshSensingDomainProperties
} from '../src/sensing-domain-visibility.js';

const metadata = {
  key: 'agent-1:sensor-7:8',
  ownerAgentId: 'agent-1',
  ownerName: 'J-16',
  sensorId: 'sensor-7',
  label: 'DETECTION (8) / 10000 m'
};

test('emits hidden state for a newly introduced sensing domain', () => {
  assert.deepEqual(buildSensingDomainControlFields(metadata, true), [
    'LaViCDomainKey=agent-1:sensor-7:8',
    'LaViCDomainOwnerAgentId=agent-1',
    'LaViCDomainOwnerName=J-16',
    'LaViCDomainSensorId=sensor-7',
    'LaViCDomainLabel=DETECTION (8) / 10000 m',
    'Visible=0'
  ]);
});

test('does not overwrite local visibility during later sensing domain updates', () => {
  const fields = buildSensingDomainControlFields(metadata, false);

  assert.equal(fields.includes('Visible=0'), false);
  assert.equal(fields.includes('Visible=1'), false);
  assert.ok(fields.includes('LaViCDomainKey=agent-1:sensor-7:8'));
});

test('omits optional empty metadata while retaining the stable key', () => {
  assert.deepEqual(buildSensingDomainControlFields({ key: 'domain-1' }, true), [
    'LaViCDomainKey=domain-1',
    'Visible=0'
  ]);
});

test('includes initial visibility for new domains and forced client snapshots only', () => {
  const initializedKeys = new Set(['known-domain']);

  assert.equal(shouldIncludeInitialDomainVisibility(initializedKeys, 'new-domain', false), true);
  assert.equal(shouldIncludeInitialDomainVisibility(initializedKeys, 'known-domain', false), false);
  assert.equal(shouldIncludeInitialDomainVisibility(initializedKeys, 'known-domain', true), true);
});

test('selects the sensing-domain owner by exact live entity id before metadata aliases', () => {
  const candidates = ['sensor-object', 'owning-agent', 'field-id'];

  assert.equal(selectSensingDomainOwnerId(
    candidates,
    (id) => id === 'owning-agent',
    () => true
  ), 'owning-agent');
});

test('falls back to exact metadata and then the first stable domain id', () => {
  const candidates = ['source-agent', 'target-object'];

  assert.equal(selectSensingDomainOwnerId(
    candidates,
    () => false,
    (id) => id === 'target-object'
  ), 'target-object');
  assert.equal(selectSensingDomainOwnerId(candidates, () => false, () => false), 'source-agent');
});

test('emits lightweight domain motion without repeating static properties', () => {
  const motion = {
    id: 2000001,
    transform: '76.1|39.2|100|0|0|0',
    azimuth: '45.2'
  };
  const staticFields = ['Type=Ground+Static', 'RadarRange=10000', 'LaViCDomainKey=domain-1'];

  assert.deepEqual(buildSensingDomainUpdateFields(motion, staticFields, false), [
    '2000001',
    'T=76.1|39.2|100|0|0|0',
    'RadarAzimuth=45.2'
  ]);
  assert.deepEqual(buildSensingDomainUpdateFields(motion, staticFields, true), [
    '2000001',
    'T=76.1|39.2|100|0|0|0',
    'RadarAzimuth=45.2',
    ...staticFields
  ]);
});

test('re-emits static domain properties only for creation, changes, or forced snapshots', () => {
  assert.equal(shouldEmitSensingDomainProperties('', 'signature-a', false), true);
  assert.equal(shouldEmitSensingDomainProperties('signature-a', 'signature-a', false), false);
  assert.equal(shouldEmitSensingDomainProperties('signature-a', 'signature-b', false), true);
  assert.equal(shouldEmitSensingDomainProperties('signature-a', 'signature-a', true), true);
});

test('maps domain owners by primary entity ids without target-id collisions', () => {
  const owningEntity = { key: 'agent-b', sourceId: 'agent-b', targetId: '' };
  const unrelatedEntity = { key: 'agent-a', sourceId: 'agent-a', targetId: 'agent-b' };
  const positionById = buildSensingDomainPositionMap([owningEntity, unrelatedEntity]);

  assert.equal(positionById.get('agent-a'), unrelatedEntity);
  assert.equal(positionById.get('agent-b'), owningEntity);
});

test('does not let a secondary source alias replace another entity primary key', () => {
  const owningEntity = { key: 'agent-b', sourceId: 'agent-b' };
  const aliasingEntity = { key: 'agent-a', sourceId: 'agent-b' };
  const positionById = buildSensingDomainPositionMap([owningEntity, aliasingEntity]);

  assert.equal(positionById.get('agent-b'), owningEntity);
});

test('uses the latest display position for a sensing-domain owner', () => {
  const rawPosition = { key: 'agent-1', lon: 76.1, lat: 39.1 };
  const displayPosition = { key: 'agent-1', lon: 76.2, lat: 39.2 };
  const positionById = buildSensingDomainPositionMap([rawPosition, displayPosition]);

  assert.equal(positionById.get('agent-1'), displayPosition);
});

test('maps metadata agent ids to the latest display position without replacing primary keys', () => {
  const primaryOwner = { key: 'agent-primary', lon: 75, lat: 39 };
  const rawPosition = { key: 'runtime-1', ownerAgentId: 'agent-1', lon: 76.1, lat: 39.1 };
  const displayPosition = { key: 'runtime-1', ownerAgentId: 'agent-1', lon: 76.2, lat: 39.2 };
  const aliasingPosition = { key: 'runtime-2', ownerAgentId: 'agent-primary', lon: 77, lat: 40 };
  const positions = [primaryOwner, rawPosition, displayPosition, aliasingPosition];
  const positionById = buildSensingDomainPositionMap(positions);

  addSensingDomainOwnerAliases(positionById, positions, (position) => position.ownerAgentId);

  assert.equal(positionById.get('agent-1'), displayPosition);
  assert.equal(positionById.get('agent-primary'), primaryOwner);
});

test('returns the already interpolated owner position without creating another sample', () => {
  const displayPosition = { key: 'runtime-1', lon: 76.2, lat: 39.2 };
  const positionById = new Map([['agent-1', displayPosition]]);

  assert.equal(findSensingDomainOwnerPosition(positionById, ['agent-1']), displayPosition);
});

test('refreshes sensing-domain menu properties only after the keepalive interval', () => {
  assert.equal(shouldRefreshSensingDomainProperties(1000, 10999, 10000), false);
  assert.equal(shouldRefreshSensingDomainProperties(1000, 11000, 10000), true);
  assert.equal(shouldRefreshSensingDomainProperties(0, 11000, 10000), true);
});

test('spreads sensing-domain property keepalives across output frames', () => {
  const budget = { remaining: 1 };

  assert.equal(claimSensingDomainPropertyRefresh(true, budget), true);
  assert.equal(claimSensingDomainPropertyRefresh(true, budget), false);
  assert.equal(claimSensingDomainPropertyRefresh(false, { remaining: 1 }), false);
});

test('keeps one sensing-domain identity when a volatile target id changes', () => {
  const initialRecord = {
    key: 'agent-1',
    position: {
      sourceId: 'agent-1',
      targetId: '',
      usageType: 8
    },
    info: { sensorId: 'sensor-7', usageType: 8 }
  };
  const liveRecord = {
    ...initialRecord,
    position: {
      ...initialRecord.position,
      targetId: 'volatile-target-123',
      sensingMediaId: 'volatile-media-123'
    }
  };

  assert.equal(
    buildSensingDomainVisualIdentity(initialRecord),
    buildSensingDomainVisualIdentity(liveRecord)
  );
  assert.equal(buildSensingDomainVisualIdentity(liveRecord), 'domain:agent-1:sensor-7:8');
});

test('keeps separate sensing domains for stable sensor ids on the same entity', () => {
  const first = buildSensingDomainVisualIdentity({
    position: { sourceId: 'agent-1', sensingMediaId: 'sensor-7', usageType: 8 }
  });
  const second = buildSensingDomainVisualIdentity({
    position: { sourceId: 'agent-1', sensingMediaId: 'sensor-8', usageType: 8 }
  });

  assert.notEqual(first, second);
});

test('Lua add-on exposes a lazy right-click sensing-domain selector', () => {
  const addOnPath = fileURLToPath(new URL('../addons/LaViCParams/main.lua', import.meta.url));
  const source = readFileSync(addOnPath, 'utf8');

  assert.match(source, /Tacview\.UI\.Renderer\.ContextMenu\.RegisterListener/);
  assert.match(source, /LaViCDomainKey/);
  assert.match(source, /Tacview\.Telemetry\.GetObjectCount\(\)/);
  assert.match(source, /Tacview\.Telemetry\.GetObjectHandleByIndex/);
  assert.match(source, /Tacview\.Telemetry\.SetNumericSample/);
  assert.match(source, /Tacview\.UI\.Menus\.AddOption/);
  assert.match(source, /ResetSensingDomainPropertyIndices/);
});
