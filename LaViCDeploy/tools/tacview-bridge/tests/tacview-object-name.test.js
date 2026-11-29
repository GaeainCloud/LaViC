import test from 'node:test';
import assert from 'node:assert/strict';

import {
  buildTacviewNativeNameFields,
  selectTacviewCallSign,
  shouldEmitTacviewCallSign
} from '../src/tacview-object-name.js';

test('overrides Tacview database names consistently for every visible entity', () => {
  const instanceName = 'J16_copy_9_copy_3';
  assert.deepEqual(buildTacviewNativeNameFields(instanceName, false, '\u200b'), [
    `Name=${instanceName}`,
    `ShortName=${instanceName}`
  ]);
});

test('keeps attached child object names hidden', () => {
  assert.deepEqual(buildTacviewNativeNameFields('Bomb', true, '\u200b'), [
    'Name=\u200b',
    'ShortName=\u200b'
  ]);
});

test('uses the same CallSign behavior for all aircraft', () => {
  assert.equal(selectTacviewCallSign('MQ-9', 'UAV instance', false), 'MQ-9');
  assert.equal(shouldEmitTacviewCallSign('MQ-9', 'UAV instance', 'agentId: 123', false), false);
});
