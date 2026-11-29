import { describe, expect, it } from "vitest";
import Fastify from "fastify";
import { Script } from "node:vm";
import { registerFactionRoutes } from "../../src/api/http/faction-routes.js";
import { renderDecisionCenterPage } from "../../src/api/http/decision-center-page.js";
import { BattleRuntimeManager } from "../../src/runtime/battle-runtime.js";
import { RuntimeStateStore } from "../../src/runtime/runtime-state-store.js";
import { battleInput, gateway, mission, patch } from "../helpers/faction-fakes.js";
import type { AgentLoopLlmProvider } from "../../src/agents/agent-loop-runner.js";
import { readTokenCounts } from "../../src/llm/request-telemetry.js";
import { missionInputSchema } from "../../src/runtime/mission-goal.js";
import { decisionCenterSetupClient } from "../../src/api/http/decision-center-setup-client.js";
import { decisionCenterClient } from "../../src/api/http/decision-center-client.js";

describe("decision center",()=>{
  it("creates task-level intent without an instance or fabricated acceptance predicate",()=>{
    const source=decisionCenterSetupClient.match(/function missionFormValue\(\)[\s\S]*?\n}\n/)![0];
    const values:Record<string,string>={goalId:'review',goalPlanningMode:'decompose',goalObjective:'核对运行状态',goalOutcomes:'状态可核查\n记录可追溯',goalConstraints:'遵守资源约束',goalDimensions:'状态覆盖\n记录完整性'};
    const read=()=>new Script(source+'\nmissionFormValue()').runInNewContext({$: (id:string)=>({value:values[id]})});
    const mission=missionInputSchema.parse(read());
    expect(mission.successCriteria).toBeUndefined();expect(mission.planningMode).toBe('decompose');
    expect(mission.expectedOutcomes).toEqual(['状态可核查','记录可追溯']);
    expect(mission.assessmentDimensions).toEqual([{id:'dimension-1',title:'状态覆盖'},{id:'dimension-2',title:'记录完整性'}]);
    values.goalDimensions=Array(33).fill('维度').join('\n');expect(read).toThrow('最多 32 项');
  });
  it("sends bodyless lifecycle requests without an empty JSON content type",async()=>{
    const app=Fastify();app.post('/api/runtime/probe',async request=>({hasBody:request.body!==undefined}));
    const source=decisionCenterClient.match(/async function api\([\s\S]*?\n}\n/)![0];
    try{
      const result=await new Script(source+"\napi('/probe','POST')").runInNewContext({
        authBlocked:false,$:()=>({value:'operator',removeAttribute(){}}),AbortController,setTimeout,clearTimeout,
        fetch:async(url:string,options:{method:'POST';headers:Record<string,string>;body?:string})=>{
          const response=await app.inject({url,method:options.method,headers:options.headers,payload:options.body});
          return {ok:response.statusCode<400,status:response.statusCode,json:async()=>response.json()};
        },
      });
      expect(result).toEqual({hasBody:false});
    }finally{await app.close();}
  });
  it("explains missing/invalid credentials, pauses retry, and accepts pasted Bearer values",async()=>{
    const source=decisionCenterClient.match(/async function api\([\s\S]*?\n}\n/)![0];
    const input={value:'',invalid:false,setAttribute(){this.invalid=true;},removeAttribute(){this.invalid=false;}};
    let authorization='';
    const context={authBlocked:false,refreshPending:true,$:()=>input,AbortController,setTimeout,clearTimeout,
      fetch:async(_url:string,options:{headers:Record<string,string>})=>{
        authorization=options.headers.Authorization??'';
        const ok=authorization==='Bearer correct-token';
        return {ok,status:ok?200:401,json:async()=>ok?{ready:true}:{code:'OPERATOR_AUTH_REQUIRED'}};
      }};
    const request=()=>new Script(source+"\napi('/probe')").runInNewContext(context);
    await expect(request()).rejects.toThrow('请先填写管理凭据');
    expect(context.authBlocked).toBe(true);expect(context.refreshPending).toBe(false);expect(input.invalid).toBe(true);
    input.value='wrong';await expect(request()).rejects.toThrow('管理凭据无效');
    input.value='  Bearer correct-token  ';expect(await request()).toEqual({ready:true});
    expect(authorization).toBe('Bearer correct-token');expect(context.authBlocked).toBe(false);expect(input.invalid).toBe(false);
  });
  it("renders a syntactically valid shell with no credential storage or raw-HTML insertion",()=>{
    const html=renderDecisionCenterPage();expect(()=>new Script(html.match(/<script>([\s\S]*)<\/script>/)![1])).not.toThrow();
    expect(html).toContain('缓存与 Token 用量');expect(html).toContain('引擎已接受 · 效果待验证');expect(html).not.toContain('localStorage');expect(html).not.toContain('innerHTML');
    expect(html).not.toContain('deliveryDialog');expect(html).not.toContain('deliverySetup');expect(html).not.toContain('missionExample');
  });
  it("links adopted/rejected plans and request usage to the correct faction and restores their history",async()=>{
    const cp=gateway(),store=new RuntimeStateStore(':memory:');let revision=0;
    const provider:AgentLoopLlmProvider={async generate(_schema,_prompt,context){
      if(context!.missionGoal!.scope.factionId==='camp-b')return {raw:'{"patches":[],"notes":[]}'};
      const r={requestId:'request-'+(++revision),agentRunId:context!.agentRunId,agentId:context!.agentId,model:'fixture',provider:'fixture',attempt:1,status:'running' as const,startedAt:Date.now(),tokens:readTokenCounts(undefined)};
      context!.onRequest?.(r);context!.onRequest?.({...r,status:'completed',tokens:readTokenCounts({prompt_tokens:100,completion_tokens:20,prompt_tokens_details:{cached_tokens:80}})});
      return {raw:JSON.stringify({patches:[patch('check')],notes:['本方状态检查']})};
    }};
    const manager=new BattleRuntimeManager(()=>cp,provider,{store});const app=Fastify();await registerFactionRoutes(app,manager,'test-token');
    try{
      const battle=await manager.start(battleInput());const red=battle.faction('camp-r');red.createMission(mission);red.activateMission('mission');await battle.tick();await red.waitForPlanning();
      const base='/api/runtime/battles/'+battle.battleRunId+'/factions/';
      expect((await app.inject({url:base+'camp-r/activity'})).statusCode).toBe(401);
      const get=(url:string)=>app.inject({url,headers:{authorization:'Bearer test-token'}});
      const result=(await get(base+'camp-r/activity')).json();expect(result.runs[0].adoption).toBe('adopted');expect(result.runs[0].changes[0].after.taskGoalId).toBe('check');
      expect(result.requests[0].agentRunId).toBe(result.runs[0].agentRunId);expect(result.totals.total).toBe(120);
      expect((await get(base+'camp-b/activity')).json().totals.calls).toBe(0);
      expect((await get(base+'camp-r/history?limit=2')).json().events).toHaveLength(2);
      expect((await get(base+'camp-r/history?limit=1000')).statusCode).toBe(400);
      red.plan(Date.now()+1500);await red.waitForPlanning();expect(red.observability.view().runs[0].adoption).toBe('rejected');
      expect(red.graph.list()).toHaveLength(1);const id=battle.battleRunId;await manager.close();
      const recovered=new BattleRuntimeManager(()=>cp,{ async generate() { return { raw: '{"patches":[],"notes":[]}' }; } },{store});try{await recovered.recover();expect(recovered.recoveryErrors()).toEqual([]);expect(recovered.get(id).faction('camp-r').observability.view().totals.calls).toBe(2);}finally{await recovered.close();}
    }finally{await manager.close();await app.close();store.close();}
  });
});
