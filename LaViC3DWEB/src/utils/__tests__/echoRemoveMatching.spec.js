import { describe, expect, it } from 'vitest';
import {
  buildEchoBaseIdCandidates,
  classifyEchoRelationLifecycle,
  collectMatchingEchoDomainBaseIds,
  collectEchoRelationIds,
  explainEchoDomainRelationMatch,
  isEchoDomainMatchedByRelation,
  parseEchoDomainBaseId,
} from '../echoRemoveMatching';

describe('echo relation lifecycle routing', () => {
  it.each([
    [1, 'ADD'],
    [3, 'UPDATE'],
  ])('keeps ECHOSENSE refresh type %s in the normal relation render path (%s)', (refershtype) => {
    expect(classifyEchoRelationLifecycle({ usage: 1, refershtype })).toEqual({
      isEchoRelation: true,
      isRemove: false,
      shouldRemoveEchoDomain: false,
      shouldUpdateRelation: true,
    });
  });

  it('keeps ECHOSENSE REMOVE scoped to the observer relation', () => {
    expect(classifyEchoRelationLifecycle({ usage: 1, refershtype: 2 })).toEqual({
      isEchoRelation: true,
      isRemove: true,
      shouldRemoveEchoDomain: false,
      shouldUpdateRelation: false,
    });
  });
});

const echoRemoveMessage = {
  src_agent: {
    agentid: 'target-agent',
    sensingmediaid: 'echo-smd',
  },
  dst_agent: {
    agentid: 'source-agent',
    sensingmediaid: 'echo-smd',
  },
  usage: 1,
  refershtype: 2,
};

describe('echo remove matching', () => {
  it('collects relation agent and sensing media ids', () => {
    const { agentIds, mediaIds } = collectEchoRelationIds(echoRemoveMessage);

    expect([...agentIds].sort()).toEqual(['source-agent', 'target-agent']);
    expect([...mediaIds]).toEqual(['echo-smd']);
  });

  it('builds only source-agent and media echo domain candidates', () => {
    const candidates = buildEchoBaseIdCandidates(echoRemoveMessage);

    expect(candidates.size).toBe(1);
    expect(candidates).toContain('target-agent_echo-smdECHOSENSE');
    expect(candidates).not.toContain('echo-smd_target-agentECHOSENSE');
    expect(candidates).not.toContain('source-agent_echo-smdECHOSENSE');
    expect(candidates).not.toContain('echo-smd_source-agentECHOSENSE');
    expect(candidates).not.toContain('target-agent_source-agentECHOSENSE');
    expect(candidates).not.toContain('source-agent_target-agentECHOSENSE');
  });

  it('matches echo domains by source agent id and one sensing media id', () => {
    expect(isEchoDomainMatchedByRelation('target-agent_echo-smdECHOSENSE', echoRemoveMessage)).toBe(true);
    expect(isEchoDomainMatchedByRelation('target-agent_echo-smd_modsig-1_field-2ECHOSENSE', echoRemoveMessage)).toBe(true);
    expect(isEchoDomainMatchedByRelation('target-agent_echo-smdECHOSENSE_3D_Sensor', echoRemoveMessage)).toBe(true);
    expect(isEchoDomainMatchedByRelation('target-agent_echo-smd_modsig-1_field-2ECHOSENSE_3D_Sensor', echoRemoveMessage)).toBe(true);
    expect(isEchoDomainMatchedByRelation('source-agent_echo-smdECHOSENSE', echoRemoveMessage)).toBe(false);
    expect(isEchoDomainMatchedByRelation('echo-smd_target-agentECHOSENSE', echoRemoveMessage)).toBe(false);
    expect(isEchoDomainMatchedByRelation('target-agent_source-agentECHOSENSE', echoRemoveMessage)).toBe(false);
    expect(isEchoDomainMatchedByRelation('target-agent_other-smdECHOSENSE', echoRemoveMessage)).toBe(false);
  });

  it('explains why each echo domain key is or is not matched', () => {
    expect(explainEchoDomainRelationMatch('target-agent_echo-smdECHOSENSE', echoRemoveMessage)).toMatchObject({
      normalizedBaseId: 'target-agent_echo-smdECHOSENSE',
      matched: true,
      matchedByCandidate: true,
      reason: 'exact_candidate',
      parsed: {
        srcId: 'target-agent',
        dstId: 'echo-smd',
        baseId: 'target-agent_echo-smdECHOSENSE',
      },
    });

    expect(explainEchoDomainRelationMatch('target-agent_echo-smd_modsig-1_field-2ECHOSENSE', echoRemoveMessage)).toMatchObject({
      normalizedBaseId: 'target-agent_echo-smd_modsig-1_field-2ECHOSENSE',
      matched: true,
      matchedByExpandedCandidate: true,
      reason: 'expanded_candidate',
    });

    expect(explainEchoDomainRelationMatch('source-agent_echo-smdECHOSENSE', echoRemoveMessage)).toMatchObject({
      matched: false,
      reason: 'src_agent_mismatch',
      parsed: {
        srcId: 'source-agent',
        dstId: 'echo-smd',
      },
    });

    expect(explainEchoDomainRelationMatch('target-agent_other-smdECHOSENSE', echoRemoveMessage)).toMatchObject({
      matched: false,
      reason: 'media_mismatch',
      parsed: {
        srcId: 'target-agent',
        dstId: 'other-smd',
      },
    });
  });

  it('matches exact candidate keys when ids contain underscores', () => {
    const messageWithUnderscores = {
      src_agent: {
        agentid: 'target_agent_1',
        sensingmediaid: 'echo_smd_1',
      },
      dst_agent: {
        agentid: 'source_agent_1',
        sensingmediaid: 'echo_smd_1',
      },
      usage: 1,
      refershtype: 2,
    };

    expect(isEchoDomainMatchedByRelation('target_agent_1_echo_smd_1ECHOSENSE', messageWithUnderscores)).toBe(true);
    expect(isEchoDomainMatchedByRelation('target_agent_1_echo_smd_1ECHOSENSE_3D_Sensor', messageWithUnderscores)).toBe(true);
    expect(isEchoDomainMatchedByRelation('target_agent_1_source_agent_1ECHOSENSE', messageWithUnderscores)).toBe(false);
  });

  it('does not match or generate candidates when media id is absent', () => {
    const messageWithoutMedia = {
      src_agent: { agentid: 'target-agent' },
      dst_agent: { agentid: 'source-agent' },
      usage: 1,
      refershtype: 2,
    };

    expect(buildEchoBaseIdCandidates(messageWithoutMedia).size).toBe(0);
    expect(isEchoDomainMatchedByRelation('target-agent_source-agentECHOSENSE', messageWithoutMedia)).toBe(false);
  });

  it('collects only the exact echo source/media pair and preserves unrelated domains', () => {
    const domains = [
      'target-agent_echo-smdECHOSENSE',
      'target-agent_echo-smdECHOSENSE_3D_Sensor',
      'target-agent_other-smdECHOSENSE',
      'other-target_echo-smdECHOSENSE',
      'other-target_other-smdDETECTION',
    ];

    expect([...collectMatchingEchoDomainBaseIds(domains, echoRemoveMessage)]).toEqual([
      'target-agent_echo-smdECHOSENSE',
    ]);
  });

  it('fails closed when an echo remove has no sensing media identity', () => {
    const messageWithoutMedia = {
      src_agent: { agentid: 'target-agent' },
      dst_agent: { agentid: 'source-agent' },
      usage: 1,
      refershtype: 2,
    };

    expect(collectMatchingEchoDomainBaseIds([
      'target-agent_echo-smdECHOSENSE',
      'other-target_echo-smdECHOSENSE',
    ], messageWithoutMedia).size).toBe(0);
  });

  it('parses 3D sensor suffix back to the 2D echo base id', () => {
    expect(parseEchoDomainBaseId('target-agent_echo-smdECHOSENSE_3D_Sensor')).toEqual({
      srcId: 'target-agent',
      dstId: 'echo-smd',
      baseId: 'target-agent_echo-smdECHOSENSE',
    });
  });
});
