import { describe, expect, it } from 'vitest';
import {
  collectAuthoritativeLifecycleRemovals,
  collectRuntimeStateRemovals,
  matchesRuntimeAgentRenderId,
  reconcileRuntimeLifecycleTombstones,
} from '../runtimeLifecycleEvents.js';

describe('runtimeLifecycleEvents', () => {
  it('collects durable removals from runtime snapshot status', () => {
    expect(collectRuntimeStateRemovals([
      { agentId: 'active-1', status: 'running', agentsSeningMediasStatus: [] },
      { agentId: 'removed-1', status: 'removed' },
      { agentId: 'removed-2', status: 'not running' },
      { agentId: '0', status: 'removed' },
    ])).toEqual(['removed-1', 'removed-2']);
    expect(collectRuntimeStateRemovals(null)).toEqual([]);
  });

  it('accepts only authoritative Gaeactor removal events and deduplicates them', () => {
    const seen = new Set();
    const events = [
      {
        eventId: 'destroy-1',
        type: 'target_destroyed',
        targetAgentId: 'target-1',
        authoritativeLifecycle: true,
        authority: 'gaeactor_lifecycle',
      },
      {
        eventId: 'sensor-remove-1',
        type: 'target_removed',
        targetAgentId: 'target-2',
        authoritativeLifecycle: true,
        authority: 'sensor',
      },
    ];

    expect(collectAuthoritativeLifecycleRemovals(events, seen)).toEqual([{
      eventId: 'destroy-1',
      targetAgentId: 'target-1',
      type: 'target_destroyed',
      role: 'lifecycle_subject',
    }]);
    expect(collectAuthoritativeLifecycleRemovals(events, seen)).toEqual([]);
  });

  it('recycles an impacting weapon only when the authoritative snapshot says it is inactive', () => {
    const event = {
      eventId: 'impact-1',
      type: 'target_destroyed',
      sourceAgentId: 'weapon-1',
      targetAgentId: 'target-1',
      reason: 'weapon_impact',
      authoritativeLifecycle: true,
      authority: 'gaeactor_lifecycle',
    };

    expect(collectAuthoritativeLifecycleRemovals([event], new Set(), {
      activeAgentIds: new Set(['platform-1']),
    })).toEqual([
      {
        eventId: 'impact-1',
        targetAgentId: 'target-1',
        type: 'target_destroyed',
        role: 'lifecycle_subject',
      },
      {
        eventId: 'impact-1:consumed-source',
        causalEventId: 'impact-1',
        targetAgentId: 'weapon-1',
        type: 'platform_removed',
        role: 'consumed_source',
      },
    ]);

    expect(collectAuthoritativeLifecycleRemovals([event], new Set(), {
      activeAgentIds: new Set(['weapon-1']),
    })).toHaveLength(1);
  });

  it('reconciles every tombstoned entity repeatedly to close async creation races', () => {
    const removed = new Set([' target-1 ', 'target-2', '']);
    const calls = [];

    expect(reconcileRuntimeLifecycleTombstones(removed, id => calls.push(id))).toBe(2);
    expect(reconcileRuntimeLifecycleTombstones(removed, id => calls.push(id))).toBe(2);
    expect(calls).toEqual(['target-1', 'target-2', 'target-1', 'target-2']);
  });

  it('matches every render artifact owned by one runtime agent without prefix collisions', () => {
    const id = 'agent-7';
    expect(matchesRuntimeAgentRenderId(id, id)).toBe(true);
    expect(matchesRuntimeAgentRenderId(`${id}dialogPosition_icon`, id)).toBe(true);
    expect(matchesRuntimeAgentRenderId(`${id}linePointEntity0`, id)).toBe(true);
    expect(matchesRuntimeAgentRenderId(`${id}_prediction`, id)).toBe(true);
    expect(matchesRuntimeAgentRenderId(`${id}_modelX`, id)).toBe(true);
    expect(matchesRuntimeAgentRenderId(`${id}rangeCircle`, id)).toBe(true);
    expect(matchesRuntimeAgentRenderId('agent-70', id)).toBe(false);
    expect(matchesRuntimeAgentRenderId('sensor-agent-7', id)).toBe(false);
  });

  it('keeps OODA domains and relations outside entity lifecycle cleanup', () => {
    const id = 'agent-7';
    expect(matchesRuntimeAgentRenderId(`${id}_media-1ECHOSENSE`, id)).toBe(false);
    expect(matchesRuntimeAgentRenderId(`${id}_media-1DETECTION`, id)).toBe(false);
    expect(matchesRuntimeAgentRenderId(`${id}_target-1_danger`, id)).toBe(false);
  });
});
