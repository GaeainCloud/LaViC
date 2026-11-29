import Fastify from 'fastify';
import pino from 'pino';
import { afterEach, describe, expect, it, vi } from 'vitest';
import { draftMissionIntent } from '../../src/llm/mission-intent-draft.js';
import { runtimeAgentConfigSchema } from '../../src/schemas/runtime.js';
import { FactionModelSettings } from '../../src/runtime/faction-model-settings.js';
import { BattleRuntimeManager } from '../../src/runtime/battle-runtime.js';
import { registerFactionRoutes } from '../../src/api/http/faction-routes.js';
import { gateway } from '../helpers/faction-fakes.js';
const config=()=>runtimeAgentConfigSchema.parse({server:{},runtime:{},controlPlane:{baseUrl:'http://localhost:19088'},logging:{},workspaces:{root:'/tmp'},llm:{provider:'openai-compatible',baseUrl:'http://fixture.test/v1',apiKey:'private-fixture-key'},models:{defaults:{planner:'draft-model'}}});
const objective='在既定预算内完成安置点配送评估，结果应有接收记录可核查。';
const draft={expectedOutcomes:['配送结果可核查'],guidanceConstraints:['遵守既定预算'],assessmentDimensions:['接收记录可追溯性'],notes:['预算金额未明确，需人工补充']};
const completion=(content:unknown,usage?:unknown)=>new Response(JSON.stringify({choices:[{message:{content:typeof content==='string'?content:JSON.stringify(content)}}],usage}));
afterEach(()=>vi.unstubAllGlobals());

describe('LLM mission intent draft',()=>{
  it('uses the configured model and a text-only prompt, reports actual usage, and does not create a run',async()=>{
    const fetch=vi.fn(async()=>completion(draft,{prompt_tokens:100,completion_tokens:25,prompt_tokens_details:{cached_tokens:40}}));vi.stubGlobal('fetch',fetch);
    const model=new FactionModelSettings(config(),pino({level:'silent'})),manager=new BattleRuntimeManager(()=>gateway(),model),app=Fastify();
    await registerFactionRoutes(app,manager,'operator',{modelSettings:model});
    try{
      const url='/api/runtime/battles/setup/mission-intent-draft',payload={objective},headers={authorization:'Bearer operator'};
      expect((await app.inject({method:'POST',url,payload})).statusCode).toBe(401);expect(fetch).not.toHaveBeenCalled();
      expect((await app.inject({method:'POST',url,headers,payload:{objective:'  '}})).statusCode).toBe(400);
      expect((await app.inject({method:'POST',url,headers,payload:{objective,worldState:{secret:true}}})).statusCode).toBe(400);
      const result=await app.inject({method:'POST',url,headers,payload});expect(result.statusCode).toBe(200);
      expect(result.json()).toMatchObject({draft,model:'draft-model',tokens:{input:100,output:25,cachedInput:40,total:125}});
      expect(manager.list()).toEqual([]);expect(result.body).not.toContain('private-fixture-key');
      const [endpoint,options]=fetch.mock.calls[0] as unknown as [string,RequestInit];expect(endpoint).toBe('http://fixture.test/v1/chat/completions');
      const body=JSON.parse(String(options.body));expect(body.model).toBe('draft-model');expect(body.messages.map((m:{content:string})=>m.content).join('')).toContain(objective);
      expect(body.messages.map((m:{content:string})=>m.content).join('')).toContain('最大并行数');
      expect(body.messages.map((m:{content:string})=>m.content).join('')).not.toContain('TaskGoal 决策 AgentLoop');
    }finally{await app.close();await manager.close();}
  });
  it('rejects Mock before any request rather than producing a fake draft',async()=>{
    const c=config();c.llm.provider='mock';const fetch=vi.fn();vi.stubGlobal('fetch',fetch);
    await expect(draftMissionIntent(c,{objective})).rejects.toThrow('当前为 Mock');expect(fetch).not.toHaveBeenCalled();
  });
  it.each(['not-json',{...draft,patches:[]},{...draft,assessmentDimensions:[{metricId:'invented'}]},{...draft,expectedOutcomes:['one\ntwo']},{...draft,notes:Array(33).fill('note')}])('rejects malformed or executable output without returning raw content',async content=>{
    vi.stubGlobal('fetch',vi.fn(async()=>completion(content)));
    await expect(draftMissionIntent(config(),{objective})).rejects.toThrow('未返回有效的任务级草稿');
  });
  it('sanitizes upstream failures and retains unknown token counts',async()=>{
    vi.stubGlobal('fetch',vi.fn(async()=>new Response('private-fixture-key',{status:401})));
    await expect(draftMissionIntent(config(),{objective})).rejects.toThrow('模型拆分失败');
    vi.stubGlobal('fetch',vi.fn(async()=>completion({...draft,guidanceConstraints:[],notes:[]})));
    expect((await draftMissionIntent(config(),{objective})).tokens.total).toBeNull();
  });
  it('cancels transport, prevents duplicate concurrent requests and frees the slot for retry',async()=>{
    const model=new FactionModelSettings(config(),pino({level:'silent'}));
    const fetch=vi.fn((_url:string,options:RequestInit)=>new Promise<Response>((_resolve,reject)=>{
      const signal=options.signal!;if(signal.aborted)reject(new Error('aborted'));else signal.addEventListener('abort',()=>reject(new Error('aborted')),{once:true});
    }));vi.stubGlobal('fetch',fetch);
    const controller=new AbortController(),pending=model.draftIntent({objective},controller.signal);
    const rejection=expect(pending).rejects.toThrow('取消或超时');
    await vi.waitFor(()=>expect(fetch).toHaveBeenCalledOnce());
    await expect(model.draftIntent({objective})).rejects.toThrow('已有任务意图正在拆分');controller.abort();await rejection;
    vi.stubGlobal('fetch',vi.fn(async()=>completion(draft)));expect((await model.draftIntent({objective})).draft).toEqual(draft);
  });
});
