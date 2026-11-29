import { mkdtemp, mkdir, writeFile, symlink, rm } from 'node:fs/promises';
import { tmpdir } from 'node:os';
import { join } from 'node:path';
import { describe, expect, it } from 'vitest';
import Fastify from 'fastify';
import { readDecisionCenterSetup } from '../../src/api/http/decision-center-setup.js';
import { registerFactionRoutes } from '../../src/api/http/faction-routes.js';
import { BattleRuntimeManager } from '../../src/runtime/battle-runtime.js';
import { gateway } from '../helpers/faction-fakes.js';
const role = `---
agent_id: observer
display_name: 运行检查员
authority_level: supervisor
mission_scope: [仿真运行]
outputs: [task_goal.create]
---
PRIVATE_PROMPT_BODY
`;
describe('decision center setup',()=>{
  it('authenticates detection and resolves the selected engine group on the server',async()=>{
    const groups=[{groupName:'run-one',pid:10,hubUrl:'http://localhost:29088',hubManagerUrl:'http://localhost:29089',wsUrl:'ws://localhost:32769'},{groupName:'run-two',pid:20,hubUrl:'http://localhost:39088',hubManagerUrl:'http://localhost:39089',wsUrl:'ws://localhost:42769'}];
    const manager=new BattleRuntimeManager(()=>gateway(),{async generate(){return {raw:'{"patches":[],"notes":[]}'}}}),app=Fastify();let selected='',lavic='';
    await registerFactionRoutes(app,manager,'operator',{discover:()=>groups,inspect:async(connection,group)=>{selected=connection.hubUrl;lavic=connection.lavicBaseUrl??'';return {recordSig:group?.groupName??null,recordSource:group?'process_group':null,factions:[],instanceCount:0,warnings:[]};}});
    try{
      expect((await app.inject({url:'/api/runtime/battles/setup/detect'})).statusCode).toBe(401);
      const headers={authorization:'Bearer operator'};
      expect((await app.inject({url:'/api/runtime/battles/setup/detect',headers})).json().groups).toHaveLength(2);
      const payload={hubUrl:groups[1].hubUrl,hubManagerUrl:groups[1].hubManagerUrl,lavicBaseUrl:'http://localhost:7982'};
      expect((await app.inject({method:'POST',url:'/api/runtime/battles/setup/inspect',payload})).statusCode).toBe(401);
      expect((await app.inject({method:'POST',url:'/api/runtime/battles/setup/inspect',payload,headers})).json().recordSig).toBe('run-two');expect(selected).toBe(groups[1].hubUrl);expect(lavic).toBe('http://localhost:7982');
      expect((await app.inject({method:'POST',url:'/api/runtime/battles/setup/inspect',payload:{...payload,hubUrl:'file:///tmp/private'},headers})).statusCode).toBe(400);
    }finally{await app.close();await manager.close();}
  });
  it('discovers Markdown-only workspaces without runtime.json and excludes symlinks outside the root',async()=>{
    const temp=await mkdtemp(join(tmpdir(),'decision-setup-')),root=join(temp,'root');
    try{
      for(const folder of [join(root,'valid'),join(root,'broken'),join(temp,'outside')])await mkdir(join(folder,'.agents'),{recursive:true});
      await writeFile(join(root,'valid','.agents','observer.md'),role);
      await writeFile(join(root,'broken','.agents','bad.md'),'missing metadata');
      await writeFile(join(temp,'outside','.agents','private.md'),role);
      await symlink(join(temp,'outside'),join(root,'escape'));
      const result=await readDecisionCenterSetup({workspaceRoot:root,connection:{hubUrl:'http://user:secret@localhost:19088?token=hidden',hubManagerUrl:'http://localhost:19089',lavicBaseUrl:'http://user:secret@localhost:7982?token=hidden'},model:{provider:'mock',planner:'fixture'}});
      expect(result.workspaces.map(w=>w.name)).toEqual(['broken','valid']);
      expect(result.workspaces.find(w=>w.name==='valid')).toMatchObject({valid:true,agents:[{agentId:'observer',displayName:'运行检查员'}]});
      expect(result.workspaces.find(w=>w.name==='broken')?.valid).toBe(false);
      expect(result.connection.hubUrl).toBe('http://localhost:19088');expect(result.connection.lavicBaseUrl).toBe('http://localhost:7982');
      expect(JSON.stringify(result)).not.toMatch(/PRIVATE_PROMPT_BODY|secret|hidden/);
    }finally{await rm(temp,{recursive:true,force:true});}
  });
  it('requires operator authentication for setup and tests only the configured connection',async()=>{
    const cp=gateway(),manager=new BattleRuntimeManager(()=>cp,{async generate(){return{raw:'{"patches":[],"notes":[]}'}}});const app=Fastify();let probes=0;
    await registerFactionRoutes(app,manager,'operator-token',{probe:async()=>{probes++;return {ok:true};}});
    try{
      for(const url of ['/api/runtime/battles/setup','/api/runtime/battles/setup/connection'])expect((await app.inject({url})).statusCode).toBe(401);
      expect(probes).toBe(0);
      const result=await app.inject({url:'/api/runtime/battles/setup/connection',headers:{authorization:'Bearer operator-token'}});
      expect(result.json()).toMatchObject({ok:true});expect(probes).toBe(1);
      expect((await app.inject({url:'/api/runtime/battles/setup',headers:{authorization:'Bearer operator-token'}})).json()).toMatchObject({workspaces:[],connection:{mode:'v1'}});
    }finally{await app.close();await manager.close();}
  });
});
