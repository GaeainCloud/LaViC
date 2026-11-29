import { mkdtemp, readFile, rm, stat } from 'node:fs/promises';
import { tmpdir } from 'node:os';
import { join } from 'node:path';
import Fastify from 'fastify';
import pino from 'pino';
import { afterEach, describe, expect, it, vi } from 'vitest';
import { FactionModelSettings } from '../../src/runtime/faction-model-settings.js';
import { runtimeAgentConfigSchema } from '../../src/schemas/runtime.js';
import { BattleRuntimeManager } from '../../src/runtime/battle-runtime.js';
import { registerFactionRoutes } from '../../src/api/http/faction-routes.js';
import { battleInput, gateway, mission } from '../helpers/faction-fakes.js';

const config = () => runtimeAgentConfigSchema.parse({ server: {}, runtime: {}, controlPlane: { baseUrl: 'http://localhost:19088' }, logging: {}, workspaces: { root: '/tmp' }, llm: { provider: 'mock', apiKeyEnv: 'FACTION_MODEL_TEST_KEY_UNSET' } });
const settings = { provider: 'openai-compatible', baseUrl: 'http://model.test/v1', planner: 'fixture', apiKey: 'private-model-key' };
afterEach(() => vi.unstubAllGlobals());

describe('faction model configuration', () => {
  it('authenticates settings, applies to an existing battle and reports the actual provider', async () => {
    const model = new FactionModelSettings(config(), pino({ level: 'silent' }));
    const manager = new BattleRuntimeManager(() => gateway(), model);
    const app = Fastify(); await registerFactionRoutes(app, manager, 'operator', { modelSettings: model });
    const headers = { authorization: 'Bearer operator' };
    const fetch = vi.fn(async () => new Response(JSON.stringify({ choices: [{ message: { content: '{"patches":[],"notes":["fixture decision"]}' } }], usage: { prompt_tokens: 10, completion_tokens: 5, total_tokens: 15 } })));
    vi.stubGlobal('fetch', fetch);
    try {
      const battle = await manager.start(battleInput());
      const faction = battle.faction('camp-r'); faction.createMission(mission); faction.activateMission(mission.missionGoalId);
      await battle.tick(); await faction.waitForPlanning(); expect(fetch).not.toHaveBeenCalled();
      expect((await app.inject({ method: 'PUT', url: '/api/runtime/battles/setup/model', payload: settings })).statusCode).toBe(401);
      const result = await app.inject({ method: 'PUT', url: '/api/runtime/battles/setup/model', payload: settings, headers });
      expect(result.statusCode).toBe(200); expect(result.body).not.toContain(settings.apiKey);
      expect((await app.inject({ url: '/api/runtime/battles/setup', headers })).json().model.provider).toBe('openai-compatible');
      faction.plan(Date.now() + 1500); await faction.waitForPlanning();
      expect(fetch).toHaveBeenCalledOnce();
      const request = fetch.mock.calls[0] as unknown as [string, RequestInit];
      expect(request[0]).toBe('http://model.test/v1/chat/completions');
      expect(JSON.parse(String(request[1].body)).model).toBe('fixture');
      expect(faction.observability.view().totals.total).toBe(15);
      expect((await app.inject({ method: 'POST', url: '/api/runtime/battles/setup/model/test', headers })).json().ok).toBe(true);
    } finally { await app.close(); await manager.close(); }
  });

  it('persists privately, preserves blank-key updates and restores on restart', async () => {
    const dir = await mkdtemp(join(tmpdir(), 'faction-model-')); const path = join(dir, 'private', 'llm.json');
    try {
      const model = new FactionModelSettings(config(), pino({ level: 'silent' }), path); await model.initialize();
      await model.update(settings);
      await model.update({ provider: 'mock', baseUrl: settings.baseUrl, planner: 'updated' });
      expect((await stat(path)).mode & 0o777).toBe(0o600);
      expect(JSON.parse(await readFile(path, 'utf8')).apiKey).toBe(settings.apiKey);
      const restored = new FactionModelSettings(config(), pino({ level: 'silent' }), path); await restored.initialize();
      expect(restored.read()).toMatchObject({ provider: 'mock', planner: 'updated', apiKeyConfigured: true, source: 'faction_override' });
      expect(JSON.stringify(restored.read())).not.toContain(settings.apiKey);
    } finally { await rm(dir, { recursive: true, force: true }); }
  });

  it('rejects invalid/missing credentials and failed writes without changing effective config', async () => {
    const model = new FactionModelSettings(config(), pino({ level: 'silent' }));
    await expect(model.update({ ...settings, apiKey: undefined })).rejects.toThrow('密钥');
    await expect(model.update({ ...settings, baseUrl: 'http://user:secret@host/v1' })).rejects.toThrow();
    expect(model.read().provider).toBe('mock');
    const dir = await mkdtemp(join(tmpdir(), 'faction-model-write-'));
    try {
      const unwritable = new FactionModelSettings(config(), pino({ level: 'silent' }), dir);
      await expect(unwritable.update(settings)).rejects.toThrow('保存失败');
      expect(unwritable.read().provider).toBe('mock');
    } finally { await rm(dir, { recursive: true, force: true }); }
  });

  it('tests only the saved provider and never returns provider error bodies', async () => {
    const model = new FactionModelSettings(config(), pino({ level: 'silent' }));
    const fetch = vi.fn(async () => new Response(settings.apiKey, { status: 401 })); vi.stubGlobal('fetch', fetch);
    expect((await model.test()).ok).toBe(false); expect(fetch).not.toHaveBeenCalled();
    await model.update(settings);
    const result = await model.test(); expect(result.ok).toBe(false); expect(JSON.stringify(result)).not.toContain(settings.apiKey);
  });
});
