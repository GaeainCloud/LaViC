import { beforeEach, describe, expect, it, vi } from 'vitest';

const { modelCampColor, primitiveModel, store } = vi.hoisted(() => {
  const hoistedPrimitiveModel = new Map();
  const hoistedModelCampColor = new Map();
  return {
    primitiveModel: hoistedPrimitiveModel,
    modelCampColor: hoistedModelCampColor,
    store: {
      getters: {
        getPrimitiveModel: hoistedPrimitiveModel,
        getshowColorCamp: false,
        getAllAgentPosition: [],
        getLinePrimitiveColl: null,
        getLabelPrimitiveColl: null,
        getPointPrimitiveColl: null,
        getBillboardCollection: null,
        getPrimitiveColl: null,
      },
      commit(type, payload) {
        if (type === 'SET_PrimitiveModel') hoistedPrimitiveModel.set(payload.key, payload.value);
        if (type === 'SET_ModelCampColor') hoistedModelCampColor.set(payload.key, payload.value);
        if (type === 'REMOVE_PrimitiveModel') hoistedPrimitiveModel.delete(payload);
        if (type === 'REMOVE_ModelCampColor') hoistedModelCampColor.delete(payload);
      },
    },
  };
});

vi.mock('../../store', () => ({ default: store }));
vi.mock('../../assets/js/dynamicLabelGenerator.js', () => ({
  DynamicLabelGenerator: class DynamicLabelGenerator {},
}));

import {
  allowAgentModelCreation,
  blockAgentModelCreation,
  createAgent,
  removeRuntimeAgentScenePrimitives,
  resetAgentModelCreationState,
} from '../../assets/js/cesiumCreateAgent.js';

const createDeferred = () => {
  let resolve;
  const promise = new Promise(next => { resolve = next; });
  return { promise, resolve };
};

describe('agent model creation gate', () => {
  let deferred;
  let scenePrimitives;

  beforeEach(() => {
    primitiveModel.clear();
    modelCampColor.clear();
    resetAgentModelCreationState();
    deferred = createDeferred();
    scenePrimitives = {
      items: [],
      contains: vi.fn(model => scenePrimitives.items.includes(model)),
      add: vi.fn(model => {
        scenePrimitives.items.push(model);
        return model;
      }),
      remove: vi.fn(model => {
        const index = scenePrimitives.items.indexOf(model);
        if (index >= 0) scenePrimitives.items.splice(index, 1);
        model.destroy?.();
        return index >= 0;
      }),
    };
    globalThis.window = {
      $viewer: {
        scene: { primitives: scenePrimitives },
      },
    };
    globalThis.Cesium = {
      Model: { fromGltfAsync: vi.fn(() => deferred.promise) },
      HeadingPitchRoll: class HeadingPitchRoll {},
      Math: { toRadians: value => value },
      Transforms: { headingPitchRollToFixedFrame: vi.fn(() => [1, 0, 0, 0, 0, 1, 0, 0, 0, 0, 1]) },
      HeightReference: { CLAMP_TO_GROUND: 1 },
      ShadowMode: { DISABLED: 0 },
      Color: { WHITE: {}, fromCssColorString: vi.fn(() => ({})) },
      ColorBlendMode: { REPLACE: 0 },
    };
  });

  it('shares one GLTF load and one scene primitive for concurrent callers', async () => {
    const model = { id: 'agent-1', destroy: vi.fn(), isDestroyed: () => false };
    const first = createAgent('agent-1', '/agent.glb', { x: 1, y: 2, z: 3 }, { campColor: '#fff' });
    const second = createAgent('agent-1', '/agent.glb', { x: 1, y: 2, z: 3 }, { campColor: '#fff' });

    expect(Cesium.Model.fromGltfAsync).toHaveBeenCalledTimes(1);
    deferred.resolve(model);

    await expect(first).resolves.toBe(model);
    await expect(second).resolves.toBe(model);
    expect(scenePrimitives.add).toHaveBeenCalledTimes(1);
    expect(primitiveModel.get('agent-1')).toBe(model);
  });

  it('disposes an in-flight model when authoritative lifecycle blocks the id', async () => {
    const model = { id: 'agent-2', destroy: vi.fn(), isDestroyed: () => false };
    const creation = createAgent('agent-2', '/agent.glb', { x: 1, y: 2, z: 3 }, { campColor: '#fff' });

    blockAgentModelCreation('agent-2');
    deferred.resolve(model);

    await expect(creation).resolves.toBe(false);
    expect(model.destroy).toHaveBeenCalledTimes(1);
    expect(scenePrimitives.add).not.toHaveBeenCalled();
    expect(primitiveModel.has('agent-2')).toBe(false);
  });

  it('allows a previously blocked id to be created again after an active snapshot', async () => {
    blockAgentModelCreation('agent-recovered');
    allowAgentModelCreation('agent-recovered');

    const model = { id: 'agent-recovered', destroy: vi.fn(), isDestroyed: () => false };
    const creation = createAgent('agent-recovered', '/agent.glb', { x: 1, y: 2, z: 3 }, { campColor: '#fff' });
    deferred.resolve(model);

    await expect(creation).resolves.toBe(model);
    expect(scenePrimitives.add).toHaveBeenCalledWith(model);
  });

  it('removes only the committed model by identity and preserves unrelated sensing primitives', async () => {
    const model = {
      id: undefined,
      destroy: vi.fn(),
      isDestroyed: vi.fn(() => false),
    };
    const sensingPrimitive = {
      id: 'other-agent_runtime-media_DETECTION',
      destroy: vi.fn(),
      isDestroyed: vi.fn(() => false),
    };
    const creation = createAgent('weapon-1', '/weapon.glb', { x: 1, y: 2, z: 3 }, { campColor: '#fff' });
    deferred.resolve(model);
    await creation;
    scenePrimitives.items.push(sensingPrimitive);
    primitiveModel.set(sensingPrimitive.id, sensingPrimitive);

    primitiveModel.delete('weapon-1');
    expect(removeRuntimeAgentScenePrimitives('weapon-1')).toBe(1);
    expect(scenePrimitives.items).toEqual([sensingPrimitive]);
    expect(scenePrimitives.remove).toHaveBeenCalledWith(model);
    expect(sensingPrimitive.destroy).not.toHaveBeenCalled();
  });
});
