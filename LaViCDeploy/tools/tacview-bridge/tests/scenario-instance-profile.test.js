import test from 'node:test';
import assert from 'node:assert/strict';

import {
  buildScenarioInstanceDisplayName,
  matchScenarioInstanceProfile,
  selectScenarioInstanceMetadata
} from '../src/scenario-instance-profile.js';

const SCENARIO_CASES = [
  ['红方-UAV4-FT7B-04', 'Weapon+Bomb', 'Bomb.GBU-12.obj'],
  ['蓝方-爱国者-AN-MPQ65-01', 'Ground+Vehicle', 'Vehicle.Truck.BM-21.obj'],
  ['蓝方-爱国者-ECS-01', 'Ground+Vehicle', 'Vehicle.Car.Humvee.obj'],
  ['蓝方-爱国者-EPP-01', 'Ground+Vehicle', 'Vehicle.Car.Humvee.obj'],
  ['蓝方-捷羚-Humvee-02', 'Ground+Vehicle', 'Vehicle.Car.Humvee.obj'],
  ['蓝方-M167-01', 'Ground+Vehicle', 'Vehicle.APC.BTR-80.obj'],
  ['蓝方-爱国者-M901-07', 'Ground+Vehicle', 'Vehicle.Truck.BM-21.obj'],
  ['蓝方-M901-06-MIM104D-02', 'Weapon+Missile', 'Missile.AGM-65.obj'],
  ['蓝方-幻影2000-02', 'Air+FixedWing', 'FixedWing.J-10.obj'],
  ['蓝方-捷羚-03-TC1-02', 'Weapon+Missile', 'Missile.AGM-65.obj'],
  ['红方-龙田机场塔台', 'Ground+Static+Building', ''],
  ['红方-UAV1-电子侦察压制', 'Air+FixedWing', 'FixedWing.MQ-9.obj'],
  ['红方-J16-01', 'Air+FixedWing', 'FixedWing.Su-30.obj'],
  ['红方-J16-01-雷霆2-08', 'Weapon+Bomb', 'Bomb.GBU-12.obj'],
  ['红方-UAV3-攻击无人机', 'Air+FixedWing', 'FixedWing.MQ-9.obj'],
  ['红方-J16-01-鹰击91-02', 'Weapon+Missile', 'Missile.AGM-65.obj']
];

test('matches every Scenario 2 equipment family by instance name', () => {
  for (const [instanceName, type, shape] of SCENARIO_CASES) {
    assert.deepEqual(matchScenarioInstanceProfile(instanceName), { type, shape }, instanceName);
  }
});

test('matches copy suffix variants without depending on runtime ids', () => {
  assert.deepEqual(
    matchScenarioInstanceProfile('蓝方-爱国者-M901-07_副本（2）'),
    { type: 'Ground+Vehicle', shape: 'Vehicle.Truck.BM-21.obj' }
  );
});

test('does not claim unrelated legacy instance names', () => {
  assert.equal(matchScenarioInstanceProfile('CCA_ISR_Integrated_UAV1_copy_3'), null);
  assert.equal(matchScenarioInstanceProfile('M60A3_TTS_Main_Battle_Tank_move_1'), null);
  assert.equal(matchScenarioInstanceProfile('military_house_副本（12）'), null);
});

test('keeps matched scenario instance names separate from shape names', () => {
  const fallback = {
    name: 'M901',
    label: '场景二-蓝方-M901发射架',
    type: 'Ground+Static+Building',
    shape: ''
  };

  assert.deepEqual(
    selectScenarioInstanceMetadata({ instanceName: '蓝方-爱国者-M901-07' }, fallback),
    {
      name: '蓝方-爱国者-M901-07',
      label: '蓝方-爱国者-M901-07',
      displayName: 'Blue-Patriot-M901-07',
      type: 'Ground+Vehicle',
      shape: 'Vehicle.Truck.BM-21.obj'
    }
  );
});

test('builds Tacview-safe ASCII labels from Scenario 2 instance names', () => {
  assert.equal(
    buildScenarioInstanceDisplayName('红方-UAV1-电子侦察压制'),
    'Red-UAV1-EW-Recon-Jamming'
  );
  assert.equal(
    buildScenarioInstanceDisplayName('红方-UAV3-攻击无人机'),
    'Red-UAV3-Strike-UAV'
  );
  assert.equal(buildScenarioInstanceDisplayName('红方-J16-01'), 'Red-J16-01');
  assert.equal(buildScenarioInstanceDisplayName('蓝方-幻影2000-02'), 'Blue-Mirage2000-02');
});

test('returns the original fallback object for unmatched legacy metadata', () => {
  const fallback = {
    name: 'J-16',
    label: 'J16_copy_9_copy_3',
    type: 'Air+FixedWing',
    shape: 'FixedWing.Su-30.obj'
  };

  assert.equal(
    selectScenarioInstanceMetadata({ instanceName: 'J16_copy_9_copy_3' }, fallback),
    fallback
  );
});
