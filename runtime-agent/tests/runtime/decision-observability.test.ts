import { describe, expect, it } from "vitest";
import { DecisionObservability } from "../../src/runtime/decision-observability.js";
import { readTokenCounts, type ModelRequestRecord } from "../../src/llm/request-telemetry.js";
import type { AgentRunRecord } from "../../src/agents/agent-run-record.js";
const request = (id: string, usage?: unknown): ModelRequestRecord => ({ requestId:id,agentId:"planner",agentRunId:"run-1",model:"fixture",provider:"fixture",attempt:1,status:"running",startedAt:1000,tokens:readTokenCounts(usage) });
const run: AgentRunRecord = {agentRunId:"run-1",agentId:"planner",authorityLevel:"supervisor",trigger:{type:"global_goal",id:"mission"},input:{worldSnapshotHash:"w",taskGoalGraphRevision:0,executorCatalogVersion:"c",agentContractHash:"h"},output:{patches:[],notes:[]},status:"running",startedAt:new Date(1000).toISOString()};
describe("decision observability",()=>{
  it("preserves missing counters and zero values without double-counting subcategories",()=>{
    expect(readTokenCounts(undefined)).toEqual({input:null,output:null,cachedInput:null,uncachedInput:null,reasoning:null,visibleOutput:null,total:null});
    expect(readTokenCounts({prompt_tokens:100,completion_tokens:20,prompt_tokens_details:{cached_tokens:80},completion_tokens_details:{reasoning_tokens:15}})).toMatchObject({input:100,cachedInput:80,uncachedInput:20,output:20,reasoning:15,visibleOutput:5,total:120});
    expect(readTokenCounts({prompt_tokens:0,completion_tokens:0,prompt_tokens_details:{cached_tokens:0}})).toMatchObject({input:0,output:0,cachedInput:0,total:0});
    expect(readTokenCounts({prompt_tokens:100,prompt_tokens_details:{cached_tokens:200},completion_tokens:"9"})).toMatchObject({cachedInput:null,output:null,total:null});
  });
  it("deduplicates request updates and keeps lifetime counters after details expire and state restores",()=>{
    const obs=new DecisionObservability({runs:2,requests:1,events:3});
    const a=request("one");obs.request(a);const end={...a,status:"completed" as const,tokens:readTokenCounts({prompt_tokens:100,completion_tokens:20,prompt_tokens_details:{cached_tokens:80}})};
    obs.request(end);obs.request(end);obs.request({...request("two"),status:"failed"});obs.request(end);obs.event({type:"fixture.retention"});
    const snapshot=obs.exportState();const recovered=new DecisionObservability({runs:2,requests:1,events:3});recovered.restore(snapshot);
    expect(recovered.view().totals).toMatchObject({calls:2,terminal:2,failed:1,total:120,reported:1,cacheReported:1});
    expect(recovered.view().cacheHitRatio).toBe(.8);expect(recovered.view().requests).toHaveLength(1);expect(recovered.view().requestsEvicted).toBe(true);
    expect(recovered.history().truncated).toBe(true);const page=recovered.history(undefined,2);const older=recovered.history(page.nextBefore!,2);expect(older.events.every(e=>e.sequence<page.nextBefore!)).toBe(true);
  });
  it("does not include unreported cache details in the weighted hit-rate denominator",()=>{
    const obs=new DecisionObservability();
    obs.request({...request("one",{prompt_tokens:100,prompt_tokens_details:{cached_tokens:50}}),status:"completed"});
    obs.request({...request("two",{prompt_tokens:900}),status:"completed"});
    obs.request({...request("three",{prompt_tokens_details:{cached_tokens:99}}),status:"completed"});
    expect(obs.view().cacheHitRatio).toBe(.5);expect(obs.view().totals.cacheReported).toBe(1);
  });
  it("separates cache reuse, dedupe and coalescing without creating model requests",()=>{
    const obs=new DecisionObservability();
    obs.journal({type:"agent.run.noop_cache_hit",agentId:"planner",trigger:run.trigger,tickId:2,semanticKey:"s",materialFingerprint:"m",graphRevision:0,executorCatalogVersion:"c",referenceRunKey:"key",referenceAgentRunId:"run-1",referenceTickId:1,skippedRunKey:"skip"});
    obs.journal({type:"agent.run.coalesced",agentId:"planner",trigger:run.trigger,tickId:2,reason:"busy",activeRunKey:"a",pendingRunKey:"p",coalescedCount:1});
    expect(obs.view().totals).toMatchObject({calls:0,reuse:1,coalesced:1,deduped:0});expect(obs.view().cacheEvents.find(e=>e.type==='agent.run.noop_cache_hit')?.referenceRunId).toBe('run-1');
  });
  it("retains cache events beyond the display limit for window totals",()=>{
    const obs=new DecisionObservability();
    for(let i=0;i<75;i++)obs.journal({type:"agent.run.coalesced",agentId:"planner",trigger:run.trigger,tickId:i,reason:"busy",activeRunKey:"a",pendingRunKey:"p",coalescedCount:1});
    expect(obs.view().cacheEvents).toHaveLength(75);
    expect(obs.view({since:Date.now()-5000}).totals.coalesced).toBe(75);
  });
  it("does not leave an interrupted adoption pending after recovery",()=>{
    const obs=new DecisionObservability();obs.journal({type:"agent.run.started",record:run});
    const saved=obs.exportState();saved.runs[0]!.status="completed";
    const recovered=new DecisionObservability();recovered.restore(saved);
    expect(recovered.view().runs[0]).toMatchObject({status:"completed",adoption:"unknown"});
  });
  it("distinguishes model completion from plan adoption and preserves interrupted requests",()=>{
    const obs=new DecisionObservability();obs.journal({type:"agent.run.started",record:run});obs.request(request("unfinished"));
    const recovered=new DecisionObservability();recovered.restore(obs.exportState());
    expect(recovered.view().runs[0]).toMatchObject({status:"cancelled",adoption:"unknown"});expect(recovered.view().requests[0]).toMatchObject({status:"interrupted",tokens:{total:null}});
    obs.journal({type:"agent.run.completed",record:{...run,status:"completed",output:{patches:[],notes:["无需变更"]}}});expect(obs.view().runs[0].adoption).toBe('no_changes');
    obs.adoption("run-1","rejected","schema mismatch");expect(obs.view().runs[0]).toMatchObject({status:"completed",adoption:"rejected",adoptionReason:"schema mismatch"});
  });
});
