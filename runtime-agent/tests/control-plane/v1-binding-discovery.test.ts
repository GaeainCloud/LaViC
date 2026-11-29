import { describe, expect, it, vi } from 'vitest';
import { bindingDetection, inspectV1Binding, v1ConnectionSchema } from '../../src/control-plane/v1-binding-discovery.js';
const group={groupName:'sr_example',pid:123,hubUrl:'http://127.0.0.1:29088',hubManagerUrl:'http://127.0.0.1:29089',wsUrl:'ws://127.0.0.1:32769'};
describe('V1 binding discovery',()=>{
  it('uses process group as a labeled suggestion, and reads actual faction identifiers',()=>{
    const r=bindingDetection({}, {agents:[{agentId:'one',iffcode:'R'}]}, {loadedagents:[{agentId:'one',agentData:{campSig:'actual-camp',iffcode:'R',campName:'本方'}}]}, group);
    expect(r).toMatchObject({recordSig:'sr_example',recordSource:'process_group',instanceCount:1,factions:[{factionId:'actual-camp',engineIffCodes:['R'],instanceCount:1}]});
    expect(r.warnings.join('')).toContain('核对');
  });
  it('does not fabricate campSig from iffcode or use stale/static group record IDs',()=>{
    const r=bindingDetection({data:{battleValid:false,recordSig:'stale'}},{agents:[{agentId:'one',iffcode:'RED'}]},null,{...group,groupName:'static'});
    expect(r.recordSig).toBeNull();expect(r.factions[0].factionId).toBe('');expect(r.factions[0].engineIffCodes).toEqual(['RED']);
    expect(bindingDetection({data:{battleValid:true,recordSig:'actual'}},null,null,group)).toMatchObject({recordSig:'actual',recordSource:'engine'});
  });
  it('preserves partial discovery when an engine endpoint is unavailable',async()=>{
    vi.stubGlobal('fetch',vi.fn(async(url:string)=>{if(url.endsWith('/AgentRuntimeState'))return {ok:true,json:async()=>({agents:[{agentId:'one',campSig:'camp',iffcode:'R'}]})};throw Error('offline');}));
    try{const r=await inspectV1Binding(group,group);expect(r.instanceCount).toBe(1);expect(r.recordSig).toBe('sr_example');expect(r.warnings.join('')).toContain('/RuntimeCapabilities');}finally{vi.unstubAllGlobals();}
  });
  it('validates explicit V1 endpoints without URL credentials or non-HTTP transports',()=>{
    expect(v1ConnectionSchema.safeParse({hubUrl:group.hubUrl,hubManagerUrl:group.hubManagerUrl,lavicBaseUrl:'file:///tmp/private'}).success).toBe(false);
    expect(v1ConnectionSchema.safeParse({hubUrl:'file:///tmp/x',hubManagerUrl:group.hubManagerUrl}).success).toBe(false);
    expect(v1ConnectionSchema.safeParse({hubUrl:'http://user:secret@localhost',hubManagerUrl:group.hubManagerUrl}).success).toBe(false);
  });
});

describe('LaViC instance faction enrichment', () => {
  const metadata = () => ({
    instances: new Map([['r1', { campSig: 'camp-red', iffcode: 'R' }], ['b1', { campSig: 'camp-blue', iffcode: 'B' }]]),
    // Reproduces the live data issue: the blue camp table accidentally repeats the red code.
    camps: new Map([['camp-red', { name: '红方', iffcode: 'R' }], ['camp-blue', { name: '蓝方', iffcode: 'R' }]]),
    warnings: [],
  });
  it('joins camp by instance ID, keeps live iffcode, and reports duplicate/stale camp definitions', () => {
    const r = bindingDetection({}, { agents: [{ agentId: 'r1', iffcode: 'R' }, { agentId: 'b1', iffcode: 'B' }] }, null, group, metadata());
    expect(r.factions).toEqual([
      { factionId: 'camp-red', displayName: '红方', engineIffCodes: ['R'], instanceCount: 1 },
      { factionId: 'camp-blue', displayName: '蓝方', engineIffCodes: ['B'], instanceCount: 1 },
    ]);
    expect(r.factionSources).toEqual({ engineCampInstances: 0, lavicCampInstances: 2, missingCampInstances: 0, missingIffInstances: 0 });
    expect(r.warnings.join('')).toContain('重复使用');
    expect(r.warnings.join('')).toContain('蓝方');
    expect(r.warnings.join('')).not.toContain('未取得 campSig');
  });
  it('does not substitute configuration iffcode when the live code is absent, or infer unmapped instances', () => {
    const r = bindingDetection({}, { agents: [{ agentId: 'r1', iffcode: '' }, { agentId: 'new-child', iffcode: 'R' }] }, null, group, metadata());
    expect(r.factionSources).toMatchObject({ missingCampInstances: 1, missingIffInstances: 1 });
    expect(r.factions[0].engineIffCodes).toEqual([]);
    expect(r.factions[1].factionId).toBe('');
    expect(r.warnings.join('')).toContain('缺少引擎 iffcode');
  });
  it('suppresses automatic iffcode assignment when different instance camps share a live code', () => {
    const r = bindingDetection({}, { agents: [{ agentId: 'r1', iffcode: 'R' }, { agentId: 'b1', iffcode: 'R' }] }, null, group, metadata());
    expect(r.factions.map(f => f.engineIffCodes)).toEqual([[], []]);
    expect(r.warnings.join('')).toContain('取消该识别码的自动填充');
  });
  it('retains direct engine ownership over a conflicting backend camp', () => {
    const r = bindingDetection({}, { agents: [{ agentId: 'r1', campSig: 'engine-camp', iffcode: 'R-live' }] }, null, group, metadata());
    expect(r.factions[0]).toMatchObject({ factionId: 'engine-camp', engineIffCodes: ['R-live'] });
    expect(r.warnings.join('')).toContain('引擎阵营与 LaViC 归属不同');
    expect(r.warnings.join('')).toContain('配置识别码与引擎不同');
  });
  it('reads actual instance endpoints with bounded concurrency and rejects mismatched or missing IDs', async () => {
    let active = 0, maximum = 0;
    const urls: string[] = [];
    vi.stubGlobal('fetch', vi.fn(async (url: string) => {
      urls.push(url);
      if (url.endsWith('/AgentRuntimeState')) return { ok: true, json: async () => ({ agents: Array.from({ length: 14 }, (_, i) => ({ agentId: String(i), iffcode: 'R' })) }) };
      if (url.endsWith('/AgentLoadedInfos')) return { ok: true, json: async () => ({ loadedagents: [] }) };
      if (url.endsWith('/RuntimeCapabilities')) return { ok: false, status: 404 };
      if (url.endsWith('/getAllCamp')) return { ok: true, json: async () => ({ code: 200, data: [{ campSig: 'camp-red', campName: '红方', iffCode: 'R' }] }) };
      active++; maximum = Math.max(maximum, active);
      await new Promise(resolve => setTimeout(resolve, 2)); active--;
      const id = new URL(url).searchParams.get('agentId');
      return { ok: true, json: async () => ({ code: 200, data: id === '1' ? null : { agentId: id === '0' ? 'wrong-id' : id, agentCamp: 'camp-red', iffcode: 'R' } }) };
    }));
    try {
      const r = await inspectV1Binding({ ...group, lavicBaseUrl: 'http://lavic.test/core/' }, group);
      expect(maximum).toBeLessThanOrEqual(6);
      expect(r.factionSources).toMatchObject({ lavicCampInstances: 12, missingCampInstances: 2, missingIffInstances: 0 });
      expect(r.warnings.join('')).toContain('2 个实例未取得有效阵营归属');
      expect(urls.some(url => url.includes('/core/getInstanceByAgentId?agentId='))).toBe(true);
      expect(urls.some(url => url.includes('/getAgentByAgentId'))).toBe(false);
    } finally { vi.unstubAllGlobals(); }
  });
  it('keeps engine metadata when LaViC is unavailable, without falsely reporting missing iffcode', async () => {
    vi.stubGlobal('fetch', vi.fn(async (url: string) => {
      if (url.startsWith('http://lavic.test/')) return { ok: false, status: 401 };
      return { ok: true, json: async () => url.endsWith('/AgentRuntimeState') ? { agents: [{ agentId: 'one', iffcode: 'R' }] } : {} };
    }));
    try {
      const r = await inspectV1Binding({ ...group, lavicBaseUrl: 'http://lavic.test' }, group);
      expect(r.factions[0]).toMatchObject({ factionId: '', engineIffCodes: ['R'] });
      expect(r.factionSources).toMatchObject({ missingCampInstances: 1, missingIffInstances: 0 });
      expect(r.warnings.join('')).not.toContain('缺少引擎 iffcode');
    } finally { vi.unstubAllGlobals(); }
  });
});
