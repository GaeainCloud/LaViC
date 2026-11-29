import { describe, expect, it } from 'vitest';
import {
  completeLaunchActionParams,
  completeTargetLocationActionParams,
  findRuntimeLocation,
  hasUsableLocation
} from '../launchActionParams.js';

const launchAction = {
  axnKeyword: 'wTWpSCUl',
  vardefs: [
    { varKeyword: 'Location', varType: 'Location', varDefault: [], access: 0 },
    { varKeyword: 'LaunchWpk', varType: 'String', varDefault: ['route0'], access: 0 },
    { varKeyword: 'targetId', varType: 'String', varDefault: [''], access: 1 }
  ]
};

const activeSuppressionAction = {
  axnKeyword: 'ActiveSuppression',
  vardefs: [
    { varKeyword: 'targetId', varType: 'String', varDefault: ['0'], access: 1 },
    { varKeyword: 'longitude', varType: 'Number', varDefault: ['0'], access: 1 },
    { varKeyword: 'latitude', varType: 'Number', varDefault: ['0'], access: 1 },
    { varKeyword: 'altitude', varType: 'Number', varDefault: ['0'], access: 1 },
    { varKeyword: 'reference', varType: 'Integer', varDefault: ['1'], access: 0 }
  ]
};

const targetPosition = {
  uildsrc: '233927034247434255',
  PARAM_longitude: 119.762254,
  PARAM_latitude: 25.6557774,
  PARAM_amsl: 0,
  PARAM_ref: 1,
  PARAM_sim_timestamp: 586.8
};

describe('completeLaunchActionParams', () => {
  it('用目标实时位置补齐隐藏 Location，并保留隐藏 LaunchWpk 默认值', () => {
    expect(completeLaunchActionParams({
      action: launchAction,
      visibleParams: { targetId: '233927034247434255' },
      runtimePositions: [targetPosition]
    })).toEqual({
      targetId: '233927034247434255',
      Location: ['119.762254', '25.6557774', '0', '1', '586.8'],
      LaunchWpk: 'route0'
    });
  });

  it('实时目标位置优先于可能过期的 Location 默认值', () => {
    const actionWithDefault = {
      ...launchAction,
      vardefs: launchAction.vardefs.map(vardef => vardef.varKeyword === 'Location'
        ? { ...vardef, varDefault: ['120', '24', '100', '1', '0'] }
        : vardef)
    };

    const params = completeLaunchActionParams({
      action: actionWithDefault,
      visibleParams: { targetId: '233927034247434255' },
      runtimePositions: [targetPosition]
    });

    expect(params.Location).toEqual(['119.762254', '25.6557774', '0', '1', '586.8']);
  });

  it('纯坐标发射保留用户选择的五元 Location', () => {
    const params = completeLaunchActionParams({
      action: launchAction,
      visibleParams: {
        targetId: '',
        Location: ['120.2', '25.1', '300', '1', '0']
      },
      runtimePositions: []
    });

    expect(params.Location).toEqual(['120.2', '25.1', '300', '1', '0']);
  });

  it('目标存在但尚无有效实时位置时拒绝发送', () => {
    expect(() => completeLaunchActionParams({
      action: launchAction,
      visibleParams: { targetId: '233927034247434255' },
      runtimePositions: []
    })).toThrow('未获取到目标 233927034247434255 的有效实时位置');
  });
});

describe('launch location helpers', () => {
  it('拒绝零点占位坐标并按字符串 ID 查找目标', () => {
    expect(hasUsableLocation(['0', '0', '0', '0', '0'])).toBe(false);
    expect(findRuntimeLocation([targetPosition], 233927034247434255n)).toEqual([
      '119.762254', '25.6557774', '0', '1', '586.8'
    ]);
  });
});

describe('completeTargetLocationActionParams', () => {
  it('把目标ID解析为运行态位置并传给主动压制动作', () => {
    expect(completeTargetLocationActionParams({
      action: activeSuppressionAction,
      visibleParams: { targetId: '233927034247434255' },
      runtimePositions: [targetPosition]
    })).toEqual({
      targetId: '233927034247434255',
      longitude: 119.762254,
      latitude: 25.6557774,
      altitude: 0,
      reference: 1
    });
  });

  it('没有目标ID时保留地图指定的固定压制位置', () => {
    expect(completeTargetLocationActionParams({
      action: activeSuppressionAction,
      visibleParams: {
        targetId: '0',
        longitude: 120.3,
        latitude: 24.8,
        altitude: 1000
      },
      runtimePositions: []
    })).toEqual({
      targetId: '0',
      longitude: 120.3,
      latitude: 24.8,
      altitude: 1000,
      reference: 1
    });
  });

  it('目标ID和有效位置都没有时拒绝发送', () => {
    expect(() => completeTargetLocationActionParams({
      action: activeSuppressionAction,
      visibleParams: { targetId: '0', longitude: 0, latitude: 0, altitude: 0 },
      runtimePositions: []
    })).toThrow('主动压制动作缺少目标ID或有效指定位置');
  });
});
