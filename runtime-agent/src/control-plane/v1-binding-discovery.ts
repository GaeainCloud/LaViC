import { z } from 'zod';
import type { DiscoveredV1ControlPlane } from './v1-discovery.js';
import { readLavicFactionMetadata, type LavicFactionMetadata } from './lavic-faction-metadata.js';
const url = (protocols: string[]) => z.string().url().refine(value => {
  const u = new URL(value);
  return protocols.includes(u.protocol) && !u.username && !u.password && !u.search && !u.hash;
}, 'Use an endpoint without credentials, query or fragment');
export const v1ConnectionSchema = z.object({
  hubUrl: url(['http:', 'https:']), hubManagerUrl: url(['http:', 'https:']),
  providerEndpoint: url(['http:', 'https:']).optional(), wsUrl: url(['ws:', 'wss:']).optional(),
  lavicBaseUrl: url(['http:', 'https:']).optional(),
}).strict();
export type V1Connection = z.infer<typeof v1ConnectionSchema>;
export interface BindingDetection {
  recordSig: string | null; recordSource: 'engine' | 'process_group' | null;
  factions: Array<{ factionId: string; displayName: string; engineIffCodes: string[]; instanceCount: number }>;
  instanceCount: number; warnings: string[];
  factionSources?: { engineCampInstances: number; lavicCampInstances: number; missingCampInstances: number; missingIffInstances: number };
}
const object = (value: unknown): Record<string, unknown> => value !== null && typeof value === 'object' && !Array.isArray(value) ? value as Record<string, unknown> : {};
const string = (value: unknown) => typeof value === 'string' ? value.trim() : typeof value === 'number' ? String(value) : '';
const unwrap = (value: unknown) => object(object(value).data ?? value);
function engineInstances(liveRaw: unknown, loadedRaw: unknown) {
  const live = unwrap(liveRaw), loaded = unwrap(loadedRaw), instances = new Map<string, Record<string, unknown>>();
  for (const item of Array.isArray(loaded.loadedagents) ? loaded.loadedagents : []) {
    const r = object(item), a = object(r.agentData), p = object(r.patternData), id = string(r.agentId ?? p.agentId ?? a.agentId);
    if (id) instances.set(id, { ...a, ...p, ...r });
  }
  for (const item of Array.isArray(live.agents) ? live.agents : []) {
    const r = object(item), id = string(r.agentId ?? r.id);
    if (id) instances.set(id, { ...instances.get(id), ...r });
  }
  return instances;
}
export function bindingDetection(capsRaw: unknown, liveRaw: unknown, loadedRaw: unknown, group?: DiscoveredV1ControlPlane, metadata?: LavicFactionMetadata): BindingDetection {
  const caps = unwrap(capsRaw), instances = engineInstances(liveRaw, loadedRaw);
  const groups = new Map<string, BindingDetection['factions'][number]>(), warnings = new Set(metadata?.warnings);
  const sources = { engineCampInstances: 0, lavicCampInstances: 0, missingCampInstances: 0, missingIffInstances: 0 };
  const iffOwners = new Map<string, Set<string>>();
  let instanceIffMismatch = 0, campMismatch = 0;
  for (const [id, instance] of instances) {
    const engineCamp = string(instance.campSig) || string(instance.agentCamp), linked = metadata?.instances.get(id);
    const camp = engineCamp || linked?.campSig || '', iff = string(instance.iffcode), definition = metadata?.camps.get(camp);
    if (engineCamp) sources.engineCampInstances++; else if (camp) sources.lavicCampInstances++; else sources.missingCampInstances++;
    if (!iff) sources.missingIffInstances++;
    if (engineCamp && linked && engineCamp !== linked.campSig) campMismatch++;
    if (iff && linked?.iffcode && iff !== linked.iffcode) instanceIffMismatch++;
    if (iff && definition?.iffcode && iff !== definition.iffcode) warnings.add(`LaViC 阵营表中 ${definition.name || camp} 的 iffCode 与引擎实时值不一致；采用按实例 ID 关联的阵营归属和引擎实时 iffcode`);
    const key = JSON.stringify([camp, camp ? '' : iff]);
    const entry = groups.get(key) ?? { factionId: camp, displayName: definition?.name || string(instance.campName) || camp || '待确认阵营', engineIffCodes: [], instanceCount: 0 };
    if (iff && !entry.engineIffCodes.includes(iff)) entry.engineIffCodes.push(iff);
    entry.instanceCount++; groups.set(key, entry);
    if (iff) { const owners = iffOwners.get(iff) ?? new Set<string>(); owners.add(camp); iffOwners.set(iff, owners); }
  }
  // Engine execution routes by iffcode. Never suggest an ambiguous cross-camp mapping.
  for (const [iff, owners] of iffOwners) if (owners.size > 1) {
    for (const entry of groups.values()) entry.engineIffCodes = entry.engineIffCodes.filter(code => code !== iff);
    warnings.add(`引擎 iffcode ${iff} 对应多个阵营或包含未确认归属，已取消该识别码的自动填充；请先核对实例归属`);
  }
  const campCodes = new Map<string, Set<string>>();
  for (const [camp, definition] of metadata?.camps ?? []) if (definition.iffcode) {
    const ids = campCodes.get(definition.iffcode) ?? new Set<string>(); ids.add(camp); campCodes.set(definition.iffcode, ids);
  }
  for (const [code, ids] of campCodes) if (ids.size > 1 && [...groups.values()].some(g => ids.has(g.factionId)))
    warnings.add(`LaViC 阵营表的 iffCode ${code} 被多个阵营重复使用；未用该字段反查阵营`);
  if (instanceIffMismatch) warnings.add(`${instanceIffMismatch} 个 LaViC 实例的配置识别码与引擎不同，采用引擎实时 iffcode`);
  if (campMismatch) warnings.add(`${campMismatch} 个实例的引擎阵营与 LaViC 归属不同，采用引擎直接报告的阵营，请核对连接与数据`);
  if (sources.missingCampInstances) warnings.add(`${sources.missingCampInstances} 个实例未取得 campSig/agentCamp；${metadata ? 'LaViC 关联未补齐' : '可配置 LaViC 业务服务地址按实例 ID 补齐'}，请确认阵营归属`);
  if (sources.missingIffInstances) warnings.add(`${sources.missingIffInstances} 个实例缺少引擎 iffcode；不会用 LaViC 配置值代替实时识别码`);
  if (!instances.size) warnings.add('未读到已加载实例，请确认想定已加载到所选引擎');
  const engineRecord = caps.battleValid === true ? string(caps.recordSig) : '';
  const groupRecord = group && group.groupName !== 'static' ? group.groupName : '';
  if (engineRecord && groupRecord && engineRecord !== groupRecord) warnings.add('引擎已绑定的 recordSig 与动态组名不同，采用引擎报告值，请检查现有绑定');
  if (!engineRecord && groupRecord) warnings.add('recordSig 来自动态引擎组名，请核对本次运行');
  if (!engineRecord && !groupRecord) warnings.add('静态组或远程引擎未报告有效 recordSig，请手动填写');
  return { recordSig: engineRecord || groupRecord || null, recordSource: engineRecord ? 'engine' : groupRecord ? 'process_group' : null,
    factions: [...groups.values()], instanceCount: instances.size, warnings: [...warnings], factionSources: sources };
}
export async function inspectV1Binding(connection: V1Connection, group?: DiscoveredV1ControlPlane): Promise<BindingDetection> {
  if (connection.providerEndpoint) {
    try {
      const response = await fetch(new URL('/v1/handshake?versions=1.0', connection.providerEndpoint), { signal: AbortSignal.timeout(5000) });
      if (!response.ok) throw new Error(String(response.status));
      const handshake = object(await response.json());
      return { recordSig: string(handshake.runFingerprint) || null, recordSource: string(handshake.runFingerprint) ? 'engine' : null,
        factions: [], instanceCount: 0, warnings: ['SimulationGateway 不公开平台原生阵营表；请使用已审核的阵营配置启动 run'] };
    } catch { return { recordSig: null, recordSource: null, factions: [], instanceCount: 0, warnings: ['SimulationGateway 握手失败'] }; }
  }
  const hubUrl = connection.hubUrl;
  const paths = ['/RuntimeCapabilities', '/AgentRuntimeState', '/AgentLoadedInfos'];
  const results = await Promise.allSettled(paths.map(async path => {
    const r = await fetch(hubUrl.replace(/\/+$/, '') + path, { signal: AbortSignal.timeout(5000) });
    if (!r.ok) throw Error(String(r.status)); return r.json();
  }));
  const [caps, live, loaded] = results.map(r => r.status === 'fulfilled' ? r.value : null);
  const ids = [...engineInstances(live, loaded).keys()];
  const metadata = connection.lavicBaseUrl && ids.length ? await readLavicFactionMetadata(connection.lavicBaseUrl, ids) : undefined;
  const report = bindingDetection(caps, live, loaded, group, metadata);
  results.forEach((r, i) => { if (r.status === 'rejected') report.warnings.push(paths[i] + ' 未返回可用数据'); });
  return report;
}
