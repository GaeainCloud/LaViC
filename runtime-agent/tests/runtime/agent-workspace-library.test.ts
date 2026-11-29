import { mkdtemp, mkdir, writeFile, rm } from 'node:fs/promises';
import { tmpdir } from 'node:os';
import { join } from 'node:path';
import { describe, expect, it, vi } from 'vitest';
import Fastify from 'fastify';
import { BattleRuntimeManager } from '../../src/runtime/battle-runtime.js';
import { RuntimeStateStore } from '../../src/runtime/runtime-state-store.js';
import { registerFactionRoutes } from '../../src/api/http/faction-routes.js';
import { gateway, snapshot, mission } from '../helpers/faction-fakes.js';
import { createApp } from '../../src/app.js';
import { runtimeAgentConfigSchema } from '../../src/schemas/runtime.js';
const role=(note='original')=>`---
agent_id: planner
display_name: 运行检查员
authority_level: supervisor
mission_scope: ['*']
outputs: [task_goal.create]
---
PRIVATE_PROMPT_${note}
`;
async function fixture(){const root=await mkdtemp(join(tmpdir(),'agent-workspace-')),path=join(root,'team');await mkdir(join(path,'.agents'),{recursive:true});const file=join(path,'.agents','planner.md');await writeFile(file,role());return {root,path,file};}
const provider={async generate(){return {raw:'{"patches":[],"notes":[]}'}}};
describe('reusable runtime-agent workspace',()=>{
  it('allows independent workspace loading while the engine write guard is held',async()=>{
    const f=await fixture(),cp=gateway();
    const app=createApp(runtimeAgentConfigSchema.parse({server:{},controlPlane:{mode:'v1',hubManagerUrl:'http://localhost:19089'},runtime:{},logging:{level:'fatal',auditFilePath:join(f.root,'audit.ndjson')},workspaces:{root:f.root}}),{controlPlane:cp});
    const manager=(app as unknown as {battleRuntimeManager:BattleRuntimeManager}).battleRuntimeManager;
    const held=vi.spyOn(manager,'protected').mockReturnValue(true);
    try{
      expect((await app.inject({method:'POST',url:'/api/runtime/agent-workspaces',payload:{path:f.path}})).statusCode).toBe(201);
      expect((await app.inject({method:'PUT',url:'/api/runtime/config',payload:{provider:'mock'}})).statusCode).toBe(409);
      expect(cp.getSnapshot).not.toHaveBeenCalled();expect(cp.dispatchBatch).not.toHaveBeenCalled();
    }finally{held.mockRestore();await app.close();await rm(f.root,{recursive:true,force:true});}
  });
  it('loads without recordSig or engine access and persists versions independently of battles',async()=>{
    const f=await fixture(),db=join(f.root,'state.sqlite');let store=new RuntimeStateStore(db);const factory=vi.fn(()=>{throw Error('engine is offline');});let manager=new BattleRuntimeManager(factory,provider,{store,workspaceRoot:f.root});const app=Fastify();await registerFactionRoutes(app,manager,'operator');
    try{
      const url='/api/runtime/agent-workspaces',payload={path:f.path};
      expect((await app.inject({method:'POST',url,payload})).statusCode).toBe(401);
      const response=await app.inject({method:'POST',url,payload,headers:{authorization:'Bearer operator'}});expect(response.statusCode).toBe(201);
      const first=response.json();expect(first.agents[0].agentId).toBe('planner');expect(first).not.toHaveProperty('recordSig');expect(response.body).not.toContain('PRIVATE_PROMPT');expect(factory).not.toHaveBeenCalled();expect(manager.list()).toEqual([]);expect(store.all()).toEqual([]);
      expect((await manager.workspaces.load(f.path)).workspaceId).toBe(first.workspaceId);expect(manager.workspaces.list()).toHaveLength(1);
      await writeFile(f.file,role('changed'));const second=await manager.workspaces.load(f.path);expect(second.workspaceId).not.toBe(first.workspaceId);
      await manager.close();store.close();await rm(f.path,{recursive:true,force:true});store=new RuntimeStateStore(db);manager=new BattleRuntimeManager(factory,provider,{store,workspaceRoot:f.root});
      expect(manager.workspaces.list()).toHaveLength(2);expect(manager.workspaces.get(first.workspaceId).agents[0].promptBody).toContain('original');expect(factory).not.toHaveBeenCalled();
    }finally{await app.close();await manager.close();store.close();await rm(f.root,{recursive:true,force:true});}
  });
  it('reuses one team across differently sized scenarios with separate faction and mission state',async()=>{
    const f=await fixture(),store=new RuntimeStateStore(':memory:'),cp=gateway();let size=1,currentRecord='';
    cp.getSnapshot.mockImplementation(async()=>({...snapshot(),recordSig:currentRecord,platforms:Array.from({length:size},(_,i)=>({agentId:'r'+(i+1),iffcode:'R',status:'moving'}))}));
    const connections:unknown[]=[];const manager=new BattleRuntimeManager((record,connection)=>{currentRecord=record;connections.push(connection);return cp;},provider,{store,workspaceRoot:f.root});
    try{
      const team=await manager.workspaces.load(f.path);
      const selectedConnection={hubUrl:'http://127.0.0.1:29088',hubManagerUrl:'http://127.0.0.1:29089',lavicBaseUrl:'http://127.0.0.1:7982'};
      const start=(recordSig:string,factionId:string)=>manager.start({recordSig,connection:selectedConnection,mode:'shadow',factions:[{factionId,displayName:'本方',engineIffCodes:['R']}],workspaceBindings:[{factionId,workspaceId:team.workspaceId}],autoTick:false});
      const small=await start('small-scenario','small-camp');expect(small.faction('small-camp').state().snapshot?.platforms).toHaveLength(1);small.faction('small-camp').createMission(mission);
      await writeFile(f.file,role('next-version'));await manager.workspaces.load(f.path);
      expect(small.faction('small-camp').contracts[0].promptBody).toContain('original');await small.stop();await small.release();size=12;
      const large=await start('large-scenario','large-camp');expect(large.battleRunId).not.toBe(small.battleRunId);expect(large.faction('large-camp').state().snapshot?.platforms).toHaveLength(12);expect(large.faction('large-camp').state().missions).toHaveLength(0);expect(large.faction('large-camp').state().goals).toHaveLength(0);expect(large.faction('large-camp').contracts[0].promptBody).toContain('original');expect(large.state().workspaceBindings).toEqual([{factionId:'large-camp',workspaceId:team.workspaceId}]);
      expect(manager.workspaces.get(team.workspaceId).agents[0].factionId).toBeUndefined();expect(connections).toEqual([selectedConnection,selectedConnection]);expect(large.state().connection).toEqual(selectedConnection);
      await manager.close();const restoredConnections:unknown[]=[];const recovered=new BattleRuntimeManager((record,connection)=>{currentRecord=record;restoredConnections.push(connection);return cp;},provider,{store,workspaceRoot:f.root});try{await recovered.recover();expect(recovered.recoveryErrors()).toEqual([]);expect(restoredConnections).toEqual([selectedConnection]);}finally{await recovered.close();}
    }finally{await manager.close();store.close();await rm(f.root,{recursive:true,force:true});}
  });
  it('rejects out-of-root paths and unknown versions without opening an engine connection',async()=>{
    const f=await fixture(),factory=vi.fn(()=>gateway()),manager=new BattleRuntimeManager(factory,provider,{workspaceRoot:f.path});
    try{await expect(manager.workspaces.load(f.root)).rejects.toThrow('WORKSPACE_SCOPE_DENIED');await expect(manager.start({recordSig:'r',factions:[{factionId:'f',displayName:'F',engineIffCodes:['R']}],workspaceBindings:[{factionId:'f',workspaceId:'missing'}]})).rejects.toThrow('WORKSPACE_NOT_FOUND');expect(factory).not.toHaveBeenCalled();}
    finally{await manager.close();await rm(f.root,{recursive:true,force:true});}
  });
});
