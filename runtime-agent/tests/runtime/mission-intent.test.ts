import { describe, expect, it, vi } from 'vitest';
import Fastify from 'fastify';
import { MissionGoalStore, missionInputSchema } from '../../src/runtime/mission-goal.js';
import { BattleRuntimeManager } from '../../src/runtime/battle-runtime.js';
import { RuntimeStateStore } from '../../src/runtime/runtime-state-store.js';
import { registerFactionRoutes } from '../../src/api/http/faction-routes.js';
import { scope, criterion, snapshot, mission, battleInput, gateway } from '../helpers/faction-fakes.js';
import { planner, patch } from '../helpers/faction-fakes.js';
const intent = { missionGoalId:'delivery-review', objective:'在既定预算内完成安置点物资配送评估', expectedOutcomes:['需求覆盖','记录可核查'], guidanceConstraints:['遵守路线与预算'], assessmentDimensions:[{id:'coverage',title:'需求覆盖情况'},{id:'traceability',title:'记录可追溯性',criterion}] };
const evidence=()=>({snapshot:snapshot(),nowMs:1000,observedAtMs:1000});

describe('task-level mission intent and review',()=>{
  it('lets commander, staff and executor advance one faction goal across successive graph revisions', async () => {
    const cp=gateway(), called:string[]=[];
    const roles=[{...planner(),agentId:'operator',authorityLevel:'frontline' as const},
      {...planner(),agentId:'staff',authorityLevel:'coordinator' as const},planner()];
    const provider={generate:vi.fn(async(_schema:unknown,_prompt:string,options?:{agentId:string})=>{
      called.push(options?.agentId??'');
      const patches=options?.agentId==='planner'?[patch('stage',{decompositionStatus:'open'})]
        :options?.agentId==='operator'?[patch('move',{kind:'action',parentTaskGoalId:'stage',ownerAgentId:'operator',authorityLevel:'frontline',objective:'执行本方可用动作',executorId:'move-r1',executorParams:{speed:2},successCriteria:{}})]:[];
      return {raw:JSON.stringify({patches,notes:[]})};
    })};
    const manager=new BattleRuntimeManager(()=>cp,provider);
    try {
      const battle=await manager.start({...battleInput(),agents:roles}),faction=battle.faction('camp-r');
      faction.createMission({missionGoalId:'mission',objective:'推进本方阶段目标',planningMode:'decompose'});
      faction.activateMission('mission');await battle.tick();await faction.waitForPlanning();
      const view=faction.state().snapshot!;const start=Date.now();
      faction.observe(view,start+6_000);faction.plan(start+6_000);await faction.waitForPlanning();
      faction.observe(view,start+22_000);faction.plan(start+22_000);await faction.waitForPlanning();
      expect(called).toEqual(['planner','staff','operator']);
      expect(faction.graph.list().map(goal=>[goal.taskGoalId,goal.kind,goal.scope?.factionId])).toEqual([
        ['stage','milestone','camp-r'],['move','action','camp-r']]);
      expect(faction.observability.view().runs.every(run=>run.adoption!=='rejected')).toBe(true);
      expect(cp.submitAgentCommand).not.toHaveBeenCalled();
    } finally {await manager.close();}
  });
  it('decomposes a narrative goal using faction world state without an executor or completion claim',async()=>{
    const cp=gateway(),prompts:string[]=[];
    const provider={generate:vi.fn(async(_schema:unknown,prompt:string)=>{prompts.push(prompt);return {raw:JSON.stringify({patches:prompts.length===1?[
      {op:'create',kind:'milestone',taskGoalId:'inspect-status',parentGlobalGoalId:'inspect',ownerAgentId:'planner',authorityLevel:'supervisor',objective:'检查本方状态',executorId:'',executorParams:{},successCriteria:{},contribution:'确认状态可读',decompositionStatus:'open',trigger:{type:'immediate'},sourceAgentRunId:'model',reason:'先确认观测'},
      {op:'create',kind:'milestone',taskGoalId:'inspect-record',parentGlobalGoalId:'inspect',ownerAgentId:'planner',authorityLevel:'supervisor',objective:'核对记录完整性',executorId:'',executorParams:{},successCriteria:{},contribution:'保留可核查记录',decompositionStatus:'open',trigger:{type:'immediate'},sourceAgentRunId:'model',reason:'再核对记录'},
    ]:[{op:'update',taskGoalId:'inspect-status',expectedRevision:0,changes:{objective:'复核变化后的本方状态'},sourceAgentRunId:'model',reason:'本方观测已变化'}],notes:[]})}})};
    const manager=new BattleRuntimeManager(()=>cp,provider);
    try{
      const battle=await manager.start(battleInput()),faction=battle.faction('camp-r');
      faction.createMission({missionGoalId:'inspect',objective:'核对本方状态与记录',planningMode:'decompose'});
      faction.activateMission('inspect');await battle.tick();await faction.waitForPlanning();
      expect(faction.graph.list().map(g=>g.taskGoalId)).toEqual(['inspect-status','inspect-record']);
      expect(faction.graph.list().every(g=>g.kind==='milestone'&&g.executorId==='')).toBe(true);
      expect(faction.state().planningReadiness[0]).toMatchObject({generatedGoals:2,planningRuns:1});
      expect(faction.missions.get('inspect').progress.result).toBe('unknown');
      expect(prompts[0]).toContain('r1');expect(prompts[0]).not.toContain('blue-secret');
      expect(cp.submitAgentCommand).not.toHaveBeenCalled();
      await battle.tick();await faction.waitForPlanning();expect(provider.generate).toHaveBeenCalledTimes(1);
      const changed=faction.state().snapshot!;changed.snapshotHash='new-faction-observation';
      const later=Date.now()+31_000;faction.observe(changed,later);faction.plan(later);await faction.waitForPlanning();
      expect(provider.generate).toHaveBeenCalledTimes(2);
      expect(faction.state().planningReadiness[0]).toMatchObject({ready:true,planningRuns:2});
      expect(faction.graph.list()).toHaveLength(2);
      expect(faction.graph.get('inspect-status')).toMatchObject({revision:1,objective:'复核变化后的本方状态'});
      expect(cp.submitAgentCommand).not.toHaveBeenCalled();
    }finally{await manager.close();}
  });
  it('persists decomposition scheduling across recovery and respects the planning budget',async()=>{
    const cp=gateway(),provider={generate:vi.fn(async()=>({raw:'{"patches":[],"notes":[]}'}))},store=new RuntimeStateStore(':memory:');
    const manager=new BattleRuntimeManager(()=>cp,provider,{store});let recovered:BattleRuntimeManager|undefined;
    try{
      const battle=await manager.start(battleInput()),faction=battle.faction('camp-r');
      faction.createMission({missionGoalId:'inspect',objective:'核对本方状态',planningMode:'decompose',planningBudget:{maxPlanningRuns:2}});
      faction.activateMission('inspect');await battle.tick();await faction.waitForPlanning();
      expect(provider.generate).toHaveBeenCalledTimes(1);
      const id=battle.battleRunId;await manager.close();recovered=new BattleRuntimeManager(()=>cp,provider,{store});await recovered.recover();
      const resumed=recovered.get(id).faction('camp-r');
      const unchanged=resumed.state().snapshot!;resumed.observe(unchanged,Date.now());resumed.plan();await resumed.waitForPlanning();
      expect(provider.generate).toHaveBeenCalledTimes(1);
      const later=Date.now()+121_000;resumed.observe(unchanged,later);resumed.plan(later);await resumed.waitForPlanning();
      expect(provider.generate).toHaveBeenCalledTimes(2);
      expect(resumed.state().planningReadiness[0]).toMatchObject({ready:false,planningRuns:2,blockers:['PLANNING_BUDGET_EXHAUSTED']});
      resumed.plan(later+121_000);await resumed.waitForPlanning();expect(provider.generate).toHaveBeenCalledTimes(2);
    }finally{await recovered?.close();await manager.close();store.close();}
  });
  it('keeps durable shadow TaskGoals visible when live V1 observations are temporarily unavailable',async()=>{
    const cp=gateway(),store=new RuntimeStateStore(':memory:');let unavailable=false;
    cp.getSnapshot=vi.fn(async()=>{if(unavailable)throw Error('EVIDENCE_UNAVAILABLE: live AgentRuntimeState required');return snapshot();});
    const provider={generate:vi.fn(async()=>({raw:JSON.stringify({patches:[{
      op:'create',kind:'milestone',taskGoalId:'inspect-state',parentGlobalGoalId:'inspect',ownerAgentId:'planner',authorityLevel:'supervisor',
      objective:'核对本方状态',executorId:'',executorParams:{},successCriteria:{},trigger:{type:'immediate'},sourceAgentRunId:'model',reason:'保存检查项',
    }],notes:[]})}))};
    const manager=new BattleRuntimeManager(()=>cp,provider,{store});let recovered:BattleRuntimeManager|undefined;
    try{
      const battle=await manager.start(battleInput()),faction=battle.faction('camp-r');
      faction.createMission({missionGoalId:'inspect',objective:'核对本方状态',planningMode:'decompose'});faction.activateMission('inspect');
      await battle.tick();await faction.waitForPlanning();expect(faction.graph.list()).toHaveLength(1);
      const id=battle.battleRunId;await manager.close();unavailable=true;
      recovered=new BattleRuntimeManager(()=>cp,provider,{store});await recovered.recover();
      expect(recovered.recoveryErrors()).toEqual([]);
      expect(recovered.get(id).state().status).toBe('waiting_for_engine');
      expect(recovered.get(id).faction('camp-r').state().goals.map(g=>g.taskGoalId)).toEqual(['inspect-state']);
      unavailable=false;await recovered.get(id).tick();
      expect(recovered.get(id).state().status).toBe('running');
    }finally{await recovered?.close();await manager.close();store.close();}
  });
  it('keeps decomposition separate from final evidence completion',()=>{
    const store=new MissionGoalStore(scope);store.create({missionGoalId:'inspect',objective:'核对状态',planningMode:'decompose',successCriteria:criterion});store.activate('inspect',false);
    const view=evidence();view.snapshot.platforms[0].status='arrived';
    expect(store.evaluate('inspect',view,false).state).toBe('active');
    expect(store.get('inspect').progress.result).toBe('satisfied');
  });
  it('accepts a validated own-faction action during decomposition without dispatching in shadow mode',async()=>{
    const cp=gateway(),provider={generate:vi.fn(async()=>({raw:JSON.stringify({patches:[{op:'create',kind:'action',taskGoalId:'action',parentGlobalGoalId:'inspect',ownerAgentId:'planner',authorityLevel:'supervisor',objective:'变更本方速度',executorId:'move-r1',executorParams:{speed:2},trigger:{type:'immediate'},sourceAgentRunId:'model',reason:'invalid'}],notes:[]})}))};
    const manager=new BattleRuntimeManager(()=>cp,provider);
    try{
      const battle=await manager.start(battleInput()),faction=battle.faction('camp-r');faction.createMission({missionGoalId:'inspect',objective:'核对本方状态',planningMode:'decompose'});faction.activateMission('inspect');
      await battle.tick();await faction.waitForPlanning();
      expect(faction.graph.list()).toMatchObject([{taskGoalId:'action',kind:'action',executorId:'move-r1',scope:{factionId:'camp-r'}}]);
      expect(faction.observability.view().runs[0].adoption).toBe('adopted');expect(cp.submitAgentCommand).not.toHaveBeenCalled();
    }finally{await manager.close();}
  });
  it('accepts narrative intent without choosing an entity and keeps unverified intent out of planning',()=>{
    const store=new MissionGoalStore(scope);const created=store.create(intent);
    expect(created.planningMode).toBe('review_only');expect(created.successCriteria).toBeUndefined();
    store.activate(intent.missionGoalId,false);
    const evaluated=store.evaluate(intent.missionGoalId,evidence(),false);
    expect(evaluated.state).toBe('active');expect(evaluated.progress.result).toBe('unknown');
    expect(evaluated.dimensionProgress?.map(d=>d.evaluation.result)).toEqual(['unknown','not_satisfied']);
    expect(()=>store.reservePlanningRun(intent.missionGoalId)).toThrow('MISSION_STATE_CONFLICT');
    expect(()=>missionInputSchema.parse({...intent,planningMode:'automatic'})).toThrow();
    expect(()=>missionInputSchema.parse({...intent,assessmentDimensions:[intent.assessmentDimensions[0],intent.assessmentDimensions[0]]})).toThrow();
  });
  it('distinguishes machine evidence, operator opinion and overall completion',()=>{
    const store=new MissionGoalStore(scope);store.create({...intent,planningMode:'review_only',successCriteria:criterion});store.activate(intent.missionGoalId,false);
    const e=evidence();e.snapshot.platforms[0].status='arrived';
    let result=store.evaluate(intent.missionGoalId,e,false);
    expect(result.dimensionProgress?.[1].evaluation.result).toBe('satisfied');expect(result.state).toBe('active');
    result=store.review(intent.missionGoalId,{expectedCriterionRevision:1,dimensionId:'coverage',assessment:'supported',note:'人工核对接收记录，但尚有待补充证据'},{snapshotRef:'view-1',observedAtMs:1000});
    expect(result.state).toBe('active');expect(result.reviews?.[0]).toMatchObject({source:'operator',snapshotRef:'view-1'});
    e.nowMs=7000;result=store.evaluate(intent.missionGoalId,e,false);expect(result.dimensionProgress?.[1].evaluation.result).toBe('unknown');
    expect(()=>store.review(intent.missionGoalId,{expectedCriterionRevision:2,dimensionId:'coverage',assessment:'supported',note:'stale'})).toThrow('MISSION_REVISION_CONFLICT');
    const changed=store.revise(intent.missionGoalId,result.revision,intent);
    expect(changed.successCriteria).toBeUndefined();expect(changed.progress.result).toBe('unknown');expect(changed.criterionRevision).toBe(2);
    expect(changed.reviews?.[0].expectedCriterionRevision).toBe(1);
  });
  it('does not request model plans or engine commands for review-only missions, and persists reviews',async()=>{
    const cp=gateway(),provider={generate:vi.fn(async()=>({raw:'{"patches":[],"notes":[]}'}))},store=new RuntimeStateStore(':memory:');
    const manager=new BattleRuntimeManager(()=>cp,provider,{store});let recovered:BattleRuntimeManager|undefined;
    try{
      const battle=await manager.start(battleInput()),faction=battle.faction('camp-r');faction.createMission(intent);faction.activateMission(intent.missionGoalId);
      await battle.tick();await faction.waitForPlanning();
      expect(provider.generate).not.toHaveBeenCalled();expect(cp.submitAgentCommand).not.toHaveBeenCalled();expect(faction.graph.list()).toEqual([]);
      faction.reviewMission(intent.missionGoalId,{expectedCriterionRevision:1,dimensionId:'coverage',assessment:'insufficient_evidence',note:'等待接收记录'});
      const id=battle.battleRunId;await manager.close();recovered=new BattleRuntimeManager(()=>cp,provider,{store});await recovered.recover();
      const restored=recovered.get(id).faction('camp-r').missions.get(intent.missionGoalId);
      expect(restored.expectedOutcomes).toEqual(intent.expectedOutcomes);expect(restored.reviews?.[0].note).toBe('等待接收记录');
    }finally{await recovered?.close();await manager.close();store.close();}
  });
  it('authenticates reviews and scopes them to the selected faction and criterion revision',async()=>{
    const manager=new BattleRuntimeManager(()=>gateway(),{async generate(){return {raw:'{"patches":[],"notes":[]}'}}});const app=Fastify();await registerFactionRoutes(app,manager,'operator');
    try{
      const battle=await manager.start(battleInput());battle.faction('camp-r').createMission(intent);
      const url='/api/runtime/battles/'+battle.battleRunId+'/factions/camp-r/missions/'+intent.missionGoalId+'/reviews';
      const payload={expectedCriterionRevision:1,dimensionId:'coverage',assessment:'insufficient_evidence',note:'待核查'},headers={authorization:'Bearer operator'};
      expect((await app.inject({method:'POST',url,payload})).statusCode).toBe(401);
      expect((await app.inject({method:'POST',url:url.replace('camp-r','camp-b'),payload,headers})).statusCode).toBe(404);
      expect((await app.inject({method:'POST',url,payload:{...payload,expectedCriterionRevision:2},headers})).statusCode).toBe(409);
      expect((await app.inject({method:'POST',url,payload,headers})).json().reviews[0].source).toBe('operator');
    }finally{await app.close();await manager.close();}
  });
  it('preserves structured legacy mission completion',()=>{
    const store=new MissionGoalStore(scope);expect(store.create(mission).planningMode).toBe('automatic');store.activate(mission.missionGoalId,false);
    const e=evidence();e.snapshot.platforms[0].status='arrived';store.evaluate(mission.missionGoalId,e,false);expect(store.evaluate(mission.missionGoalId,e,false).state).toBe('succeeded');
  });
});
