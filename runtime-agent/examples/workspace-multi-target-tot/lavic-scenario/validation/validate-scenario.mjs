import assert from "node:assert/strict";
import fs from "node:fs";
import path from "node:path";
import { fileURLToPath } from "node:url";

const here = path.dirname(fileURLToPath(import.meta.url));
const scenarioPath = path.resolve(here, "../multi-target-tot-lavic-scenario.json");
const manifestPath = path.join(here, "expected-manifest.json");
const scenario = JSON.parse(fs.readFileSync(scenarioPath, "utf8"));
const manifest = JSON.parse(fs.readFileSync(manifestPath, "utf8"));

assert.equal(scenario.length, 1, "ExportSimulation must contain exactly one scenario");
const exported = scenario[0];
const agents = exported.agents;
const instances = exported.agentInstances;
const patternAgents = exported.agentRunningPatterns[0].patternAgents;

assert.equal(agents.length, manifest.counts.total, "agent template count");
assert.equal(instances.length, manifest.counts.total, "agent instance count");
assert.equal(patternAgents.length, manifest.counts.total, "pattern agent count");
assert.equal(manifest.ids.platforms.length, manifest.counts.platforms, "platform manifest count");
assert.equal(manifest.ids.weapons.length, manifest.counts.weapons, "weapon manifest count");
assert.equal(manifest.ids.targets.length, manifest.counts.targets, "target manifest count");

const ids = agents.map((agent) => agent.entitySignature);
assert.equal(new Set(ids).size, ids.length, "entitySignature values must be unique");
assert.equal(new Set(agents.map((agent) => agent.agentKey)).size, agents.length, "agentKey values must be unique");
const scriptIds = agents.flatMap((agent) => [...(agent.axns ?? []), ...(agent.oodas ?? [])].map((item) => item.scriptId));
assert.equal(new Set(scriptIds).size, scriptIds.length, "action and OODA scriptId values must be unique");
const modelIds = agents.filter((agent) => agent.model).map((agent) => agent.model.sig);
assert.equal(new Set(modelIds).size, modelIds.length, "model sig values must be unique");
assert.deepEqual(new Set(instances.map((instance) => instance.agentInstId)), new Set(ids), "instances must reference all templates");
assert.deepEqual(new Set(patternAgents.map((agent) => agent.agentInstId)), new Set(ids), "running pattern must reference all instances");

const byId = new Map(agents.map((agent) => [agent.entitySignature, agent]));
const instanceById = new Map(instances.map((instance) => [instance.agentInstId, instance]));
const patternById = new Map(patternAgents.map((agent) => [agent.agentInstId, agent]));
const autoStartUavs = new Set(manifest.autoStartUavs);

function assertSensingAndEchoRadii(originalSensingRadii, expectedEchoCount) {
  const sensing = agents.flatMap((agent) => (agent.fldmds ?? []).flatMap((field) =>
    (field.smds ?? []).filter((media) => media.frqusage === 8)));
  const scaledBack = sensing.map((media) => media.radius * 3).sort((a, b) => a - b);
  const expected = [...originalSensingRadii].sort((a, b) => a - b);
  assert.equal(scaledBack.length, expected.length, "active sensing media count");
  scaledBack.forEach((radius, index) =>
    assert(Math.abs(radius - expected[index]) < 1e-6, `active sensing radius ${index} must be one third`));
  const echoes = agents.flatMap((agent) => (agent.fldmds ?? []).flatMap((field) =>
    (field.smds ?? []).filter((media) => media.frqusage === 1)));
  assert.equal(echoes.length, expectedEchoCount, "echo media count");
  echoes.forEach((media) => assert.equal(media.radius, 300, "echo radius must remain unchanged"));
}

assertSensingAndEchoRadii([5000,5000,5000,5000,5000,5000,10000,15000,15000], 11);

for (const [id, pattern] of patternById) {
  const startupControl = variableMap(byId.get(id)).get("startup_control")?.[0];
  if (autoStartUavs.has(id)) {
    assert(pattern.speed0 > 0, `${id} autonomous UAV startup speed`);
    assert.equal(pattern.speed0, pattern.waypoints[0].wps[0].speed, `${id} autonomous route speed`);
    assert.equal(startupControl, "uav_autonomous", `${id} startup control`);
  } else {
    assert.equal(pattern.speed0, 0, `${id} must await runtime-agent before moving`);
    assert.equal(startupControl, "runtime_agent", `${id} startup control`);
  }
}

for (const [weaponId, parentPath] of Object.entries(manifest.parentPaths)) {
  const instance = instanceById.get(weaponId);
  assert(instance, `missing weapon instance ${weaponId}`);
  assert.equal(instance.asmParentPath, parentPath, `${weaponId} parent path`);
  const [carrierId] = parentPath.split("/");
  assert(byId.has(carrierId), `${weaponId} carrier ${carrierId} must exist`);
  assert.equal(instance.instanceNodeType, 2, `${weaponId} must be a child instance`);
}

function variableMap(agent) {
  return new Map(agent.vardefs.map((definition) => [definition.varKeyword, definition.varDefault]));
}

for (const id of manifest.ids.platforms) {
  const agent = byId.get(id);
  assert(agent, `missing platform ${id}`);
  assert(variableMap(agent).has("runtime_agent_id"), `${id} runtime_agent_id`);
  assert(agent.waypoints[0].wps.length >= manifest.routePointCounts[id], `${id} route point count`);
  for (const waypoint of agent.waypoints[0].wps) {
    assert.equal(waypoint.wpsCore.length, 5, `${id} waypoint core width`);
    assert(waypoint.wpsCore.slice(0, 3).every(Number.isFinite), `${id} waypoint coordinates`);
    assert(Number.isFinite(waypoint.speed), `${id} waypoint speed`);
  }
  if (id.startsWith("blue-isr-uav-")) {
    assert.equal(agent.missionableDynamics[0].dynPluginName, "iagnt_dynamics_evtol_simple", `${id} EVTOL dynamics`);
    assert(agent.axns.some((item) => item.axnKeyword === "ChangePlatformParams"), `${id} ChangePlatformParams action`);
    assert.equal(agent.fldmds[0].smds[0].radius, 5000, `${id} sensing radius`);
    const routeKey = agent.waypoints[0].wpsKey;
    for (const keyword of ["AutoTakeOff", "AutoFlyTo"]) {
      const script = agent.axns.find((item) => item.axnKeyword === keyword)?.axnScript.join("\n") ?? "";
      assert(script.includes('Agent.variables["FlyStatus"].get();'), `${id} ${keyword} FlyStatus access`);
      assert(!script.includes("get();c"), `${id} ${keyword} syntax`);
      assert(!script.includes("Agent._position()"), `${id} ${keyword} unused position call`);
      assert(script.includes(`Agent.waypointpacks["${routeKey}"]`), `${id} ${keyword} route binding`);
    }
  }
}

for (const id of manifest.ids.weapons) {
  const agent = byId.get(id);
  const variables = variableMap(agent);
  assert(agent, `missing weapon ${id}`);
  assert.equal(agent.agentCampName, "蓝方", `${id} camp`);
  assert(variables.has("carrier_agent_id"), `${id} carrier variable`);
  assert(variables.has("target_agent_id"), `${id} target variable`);
  assert(variables.has("munition_status"), `${id} status variable`);
  const dynamics = agent.missionableDynamics?.[0];
  assert(dynamics, `${id} dynamics`);
  if (id.startsWith("blue-loiter-")) {
    assert.equal(dynamics.dynPluginName, "iagnt_dynamics_loiter_munition", `${id} loiter dynamics`);
    for (const action of ["launchLoiterMunition", "loiterInTargetArea", "confirmLoiterAttack", "cancelLoiterAttack", "retargetLoiterMunition"]) {
      assert(agent.axns.some((item) => item.axnKeyword === action), `${id} action ${action}`);
    }
  } else {
    assert.equal(dynamics.dynPluginName, "iagnt_dynamics_missile_targeting", `${id} missile dynamics`);
    for (const action of ["launchWeapon", "changeWeaponTarget", "selfDestroyWeapon", "LifeSpanInvalidStopStepClearRes"]) {
      assert(agent.axns.some((item) => item.axnKeyword === action), `${id} action ${action}`);
    }
  }
}

for (const [id, requirement] of Object.entries(manifest.targetRequirements)) {
  const agent = byId.get(id);
  const variables = variableMap(agent);
  assert(agent, `missing target ${id}`);
  assert.equal(agent.agentCampName, "红方", `${id} camp`);
  assert.equal(Number(variables.get("required_hits")[0]), requirement.requiredHits, `${id} required hits`);
  assert.equal(Number(variables.get("hit_radius_m")[0]), requirement.hitRadiusM, `${id} hit radius`);
  assert.equal(Number(variables.get("objective_contribution")[0]), requirement.objectiveContribution, `${id} objective contribution`);
  assert(agent.oodas.some((ooda) => ooda.oodaName === "multiTargetHitAssessment"), `${id} hit-assessment OODA`);
  assert(agent.oodas.some((ooda) => ooda.oodaName === "生成回波"), `${id} echo OODA`);
  assert(agent.fldmds?.length > 0, `${id} echo field`);
  const echoScript = agent.oodas.find((ooda) => ooda.oodaName === "生成回波").oodaScript.join("\n");
  assert(echoScript.includes(agent.fldmds[0].fldmdkwd), `${id} echo OODA field key`);
  assert(echoScript.includes("Agent.event.a_iffcode == Agent.event.self_iffcode"), `${id} echo OODA must exclude the sensing side by iffcode`);
  assert(!echoScript.includes("Agent.event.aid == Agent.event.self_id"), `${id} echo OODA must not use the obsolete self-instance-only guard`);
  assert(!agent.fldmds[0].fldmdkwd.startsWith("field_"), `${id} echo field keyword must not use the engine-reserved field_ key prefix`);
  assert(!agent.axns.some((item) => /mark.*destroyed|markDestroyed/i.test(item.axnKeyword)), `${id} must not expose manual destruction`);
  requirement.acceptedWeapons.forEach((weaponId) => assert(byId.has(weaponId), `${id} accepted weapon ${weaponId}`));
}

for (const instance of instances) {
  assert(!Object.hasOwn(instance, "fldmds"), `${instance.agentInstId} must not duplicate template fldmds in AgentInstance DTO`);
}

for (const agent of agents) {
  assert.equal(agent.ncycles, 1, `${agent.entitySignature} 10 Hz engine step divider`);
  if (agent.model) {
    const serializedModel = JSON.stringify(agent.model);
    assert(!serializedModel.includes("forest-fire-lavic-scenario/assets/"), `${agent.entitySignature} stale asset prefix`);
  }
}

assert.equal(exported.simulation.runningPatterns[0].patternAgentUpdates.length, manifest.counts.total, "simulation pattern updates");
assert.equal(exported.agentRunningPatterns[0].timelines.length, 0, "timelines intentionally event-driven");

console.log("S02 scenario validation passed");
console.log(JSON.stringify(manifest.counts));
