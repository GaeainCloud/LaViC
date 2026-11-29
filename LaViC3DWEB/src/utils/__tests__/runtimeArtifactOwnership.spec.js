import { describe, expect, it } from 'vitest';
import {
  collectAttachedRuntimeDescendants,
  getRuntimeDomainModsig,
  getAttachedRuntimeParentId,
  getRuntimeRelationAgentIds,
  isDetectionRuntimeDomain,
  isEchoRuntimeDomainFromSensingSignatures,
  isParallelRuntimeDomainUsage,
  isRuntimeDomainOwnedByAgent,
  isRuntimeRelationAttachedToAgent,
} from '../runtimeArtifactOwnership.js';

describe('runtime artifact ownership', () => {
  it('matches domain position and domain info ownership exactly', () => {
    expect(isRuntimeDomainOwnedByAgent({ uildsrc: 'agent-1' }, 'agent-1')).toBe(true);
    expect(isRuntimeDomainOwnedByAgent({ mSensorid: 'agent-1' }, 'agent-1')).toBe(true);
    expect(isRuntimeDomainOwnedByAgent({ uildsrc: 'agent-10' }, 'agent-1')).toBe(false);
    expect(isRuntimeDomainOwnedByAgent({ uildsrc: 'other', uilddst: 'agent-1' }, 'agent-1')).toBe(false);
  });

  it('matches only exact relation endpoints', () => {
    const relation = {
      src_agent: { agentid: 'sensor-1' },
      dst_agent: { agentid: 'target-1' },
    };

    expect(getRuntimeRelationAgentIds(relation)).toEqual(['sensor-1', 'target-1']);
    expect(isRuntimeRelationAttachedToAgent(relation, 'sensor-1')).toBe(true);
    expect(isRuntimeRelationAttachedToAgent(relation, 'target-1')).toBe(true);
    expect(isRuntimeRelationAttachedToAgent(relation, 'target')).toBe(false);
  });

  it('supports flat communication-style relation ids without widening matches', () => {
    const relation = { srcAgent: 'agent-a', dstAgent: 'agent-b' };
    expect(getRuntimeRelationAgentIds(relation)).toEqual(['agent-a', 'agent-b']);
    expect(isRuntimeRelationAttachedToAgent(relation, 'agent-b')).toBe(true);
    expect(isRuntimeRelationAttachedToAgent(relation, 'agent')).toBe(false);
  });

  it('preserves parallel echo media while keeping other domain usages single-instance', () => {
    expect(isParallelRuntimeDomainUsage(1)).toBe(true);
    expect(isParallelRuntimeDomainUsage('1')).toBe(true);
    expect(isParallelRuntimeDomainUsage(3)).toBe(false);
    expect(isParallelRuntimeDomainUsage(8)).toBe(false);
  });

  it('matches dependent echoes by the removed sensing source signature', () => {
    const sourceSignatures = new Set(['source-modsig']);
    const echo = {
      PARAM_wave_usage: 1,
      PARAM_wave_modsig_id: 'source-modsig',
      uildsrc: 'target-agent',
    };

    expect(getRuntimeDomainModsig(echo)).toBe('source-modsig');
    expect(isEchoRuntimeDomainFromSensingSignatures(echo, sourceSignatures)).toBe(true);
    expect(isEchoRuntimeDomainFromSensingSignatures({
      ...echo,
      PARAM_wave_modsig_id: 'other-source',
    }, sourceSignatures)).toBe(false);
    expect(isEchoRuntimeDomainFromSensingSignatures({
      ...echo,
      PARAM_wave_usage: 8,
    }, sourceSignatures)).toBe(false);
  });

  it('identifies only usage=8 domains as sensing sources', () => {
    expect(isDetectionRuntimeDomain({ PARAM_wave_usage: 8 })).toBe(true);
    expect(isDetectionRuntimeDomain({ usageType: '8' })).toBe(true);
    expect(isDetectionRuntimeDomain({ PARAM_wave_usage: 1 })).toBe(false);
  });

  it('extracts only a currently attached parent id', () => {
    expect(getAttachedRuntimeParentId({
      PARAM_attached: 1,
      PARAM_attached_agentid: ' parent-1 ',
    })).toBe('parent-1');
    expect(getAttachedRuntimeParentId({
      PARAM_attached: 0,
      PARAM_attached_agentid: 'parent-1',
    })).toBe('');
    expect(getAttachedRuntimeParentId({
      PARAM_attached: 1,
      PARAM_attached_agentid: '0',
    })).toBe('');
  });

  it('collects all attached descendants once even when ownership data contains a cycle', () => {
    const childrenByParent = new Map([
      ['parent-1', new Set(['child-1', 'child-2'])],
      ['child-1', new Set(['grandchild-1'])],
      ['grandchild-1', new Set(['parent-1'])],
    ]);

    expect(collectAttachedRuntimeDescendants(childrenByParent, 'parent-1')).toEqual([
      'child-1',
      'child-2',
      'grandchild-1',
    ]);
  });
});
