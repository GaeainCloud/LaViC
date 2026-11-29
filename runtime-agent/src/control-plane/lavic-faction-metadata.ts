/** Read-only enrichment by exact instance ID, never by a model's default camp or color. */
export interface LavicFactionMetadata {
  instances: Map<string, { campSig: string; iffcode: string }>;
  camps: Map<string, { name: string; iffcode: string }>;
  warnings: string[];
}
const object = (value: unknown): Record<string, unknown> =>
  value !== null && typeof value === 'object' && !Array.isArray(value) ? value as Record<string, unknown> : {};
const string = (value: unknown) => typeof value === 'string' ? value.trim() : '';

export async function readLavicFactionMetadata(baseUrl: string, agentIds: string[]): Promise<LavicFactionMetadata> {
  const result: LavicFactionMetadata = { instances: new Map(), camps: new Map(), warnings: [] };
  // A shared deadline and bounded concurrency keep large scenarios and offline services bounded.
  const signal = AbortSignal.timeout(8000);
  const base = baseUrl.replace(/\/+$/, '');
  async function get(path: string): Promise<unknown> {
    const response = await fetch(base + path, { signal, redirect: 'error' });
    if (!response.ok) throw new Error('LaViC endpoint unavailable');
    const raw = await response.json(), envelope = object(raw);
    if (envelope.code !== undefined && envelope.code !== 200 && envelope.code !== '200') throw new Error('LaViC request failed');
    return envelope.data ?? raw;
  }
  const camps = (async () => {
    try {
      const data = await get('/getAllCamp');
      if (!Array.isArray(data)) throw new Error('Invalid camps');
      for (const item of data) {
        const camp = object(item), id = string(camp.campSig);
        if (id) result.camps.set(id, { name: string(camp.campName), iffcode: string(camp.iffCode) });
      }
    } catch { result.warnings.push('LaViC 阵营表读取失败，阵营名称可能不可用；请检查业务服务地址与访问权限'); }
  })();
  let next = 0, failed = 0;
  await Promise.all(Array.from({ length: Math.min(6, agentIds.length) }, async () => {
    while (next < agentIds.length && !signal.aborted) {
      const id = agentIds[next++];
      try {
        const data = object(await get('/getInstanceByAgentId?agentId=' + encodeURIComponent(id)));
        // A null/mismatched response must not be attached to the requested engine instance.
        const campSig = string(data.agentCamp) || string(data.campSig);
        if (string(data.agentId) !== id || !campSig) throw new Error('Instance mapping unavailable');
        result.instances.set(id, { campSig, iffcode: string(data.iffcode) });
      } catch { failed++; }
    }
  }));
  await camps;
  failed += agentIds.length - next;
  if (failed) result.warnings.push(`LaViC 有 ${failed} 个实例未取得有效阵营归属；请核对业务服务是否对应所选引擎，运行中新生成的实例也可能尚未登记`);
  return result;
}
