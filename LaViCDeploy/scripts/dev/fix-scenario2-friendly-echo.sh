#!/usr/bin/env bash
set -euo pipefail

SCRIPT_DIR=$(cd -- "$(dirname -- "${BASH_SOURCE[0]}")" && pwd)
DEPLOY_ROOT=$(cd -- "$SCRIPT_DIR/../.." && pwd)
ENV_FILE="${ENV_FILE:-$DEPLOY_ROOT/.env.dev}"

if [[ ! -f "$ENV_FILE" ]]; then
  echo "Missing env file: $ENV_FILE" >&2
  exit 1
fi

set -a
# shellcheck disable=SC1090
. "$ENV_FILE"
set +a

MONGO_CONTAINER="${MONGO_CONTAINER:-lavic-dev-mongo}"
MONGO_DATABASE="${MONGO_DATABASE:-lavic}"
MONGO_AUTH_DATABASE="${MONGO_AUTH_DATABASE:-$MONGO_DATABASE}"
if [[ -z "${MONGO_APP_USERNAME:-}" || -z "${MONGO_APP_PASSWORD:-}" ]]; then
  echo "MONGO_APP_USERNAME and MONGO_APP_PASSWORD must be configured in $ENV_FILE" >&2
  exit 1
fi
MONGO_PORT="${MONGO_PORT:-27017}"
export MONGO_APP_USERNAME MONGO_APP_PASSWORD MONGO_DATABASE MONGO_AUTH_DATABASE MONGO_PORT

docker exec -i \
  -e MONGO_APP_USERNAME -e MONGO_APP_PASSWORD -e MONGO_DATABASE -e MONGO_AUTH_DATABASE -e MONGO_PORT \
  "$MONGO_CONTAINER" mongosh --quiet --nodb --file /dev/stdin <<'MONGO_JS'
const env = process.env;
const db = connect(`mongodb://${encodeURIComponent(env.MONGO_APP_USERNAME)}:${encodeURIComponent(env.MONGO_APP_PASSWORD)}@127.0.0.1:${encodeURIComponent(env.MONGO_PORT)}/${encodeURIComponent(env.MONGO_DATABASE)}?authSource=${encodeURIComponent(env.MONGO_AUTH_DATABASE)}`);
const simulationId = "sostep_234267188286939137";
const backupId = "scenario2-friendly-echo-before-20260923";
const multiTargetBackupId = "scenario2-multi-target-echo-before-20260930";
const blueAgentIds = [
  "AGENTKEY_234267185500610560", // Mirage 2000-5
  "AGENTKEY_234267185755807744", // AN/MPQ-65 radar
  "AGENTKEY_234267185848737792", // M901 launcher
  "AGENTKEY_234267186140504064", // MIM-104D
  "AGENTKEY_234267186273542144", // ECS
  "AGENTKEY_234267186371190784", // M167
  "AGENTKEY_234267186598862848", // TC-1
  "AGENTKEY_234267187107160064", // EPP
  "AGENTKEY_234267187813638144"  // Humvee
];
const requiredRootEchoProfiles = new Map([
  ["AGENTKEY_234267185755807744", {
    fieldKey: "field_234496700000000003",
    modsig: "234496700000000004"
  }],
  ["AGENTKEY_234267186273542144", {
    fieldKey: "field_234496700000000001",
    modsig: "234496700000000002"
  }]
]);

function requireDocument(collection, id) {
  const document = collection.findOne({_id: id});
  if (!document) {
    throw new Error(`Missing ${collection.getName()} document: ${id}`);
  }
  return document;
}

function deepCopy(value) {
  return EJSON.parse(EJSON.stringify(value));
}

function isReflectionOoda(ooda) {
  if (ooda.oodaUsageFilter !== 8) {
    return false;
  }
  return (ooda.oodaScript || []).some(line => {
    const text = String(line);
    return text.includes("Agent.smd_create") && text.includes("E_FMD_WKMD_REFLECTION_");
  });
}

function isExplosionOoda(ooda) {
  return ooda.oodaUsageFilter === 9;
}

function requiresFriendlyGuard(ooda) {
  return isReflectionOoda(ooda) || isExplosionOoda(ooda);
}

function reflectionField(agent) {
  return (agent.fldmds || []).find(field =>
    (field.smds || []).some(smd => smd.mode === 999 || smd.frqusage === 1)
  );
}

function reflectionFieldKey(agent, ooda) {
  const script = (ooda?.oodaScript || []).map(String).join("\n");
  const match = script.match(/var\s+fldkey\s*=\s*"([^"]+)"/);
  return match?.[1] || reflectionField(agent)?.fldmdkey || "";
}

function canonicalReflectionScript(fieldKey) {
  return [
    "// 只为异阵营探测源生成回波；事件两端顺序变化时仍能正确识别探测源。",
    "var eventType = parse_object_to_string(Agent.event.event_type);",
    "var selfId = parse_object_to_string(Agent.event.self_id);",
    "var sensorId = parse_object_to_string(Agent.event.aid);",
    "var sensorIff = Agent.event.a_iffcode;",
    "var sensorLon = Agent.event.alon;",
    "var sensorLat = Agent.event.alat;",
    "var sensorHgt = Agent.event.ahgt;",
    "var sensorRef = Agent.event.aref;",
    "if (sensorId == selfId)",
    "{",
    "    sensorId = parse_object_to_string(Agent.event.bid);",
    "    sensorIff = Agent.event.b_iffcode;",
    "    sensorLon = Agent.event.blon;",
    "    sensorLat = Agent.event.blat;",
    "    sensorHgt = Agent.event.bhgt;",
    "    sensorRef = Agent.event.bref;",
    "}",
    "if (sensorId == selfId || sensorId == \"0\") { return; }",
    "if (parse_object_to_string(sensorIff) == Agent._iffcode()) { return; }",
    `var fldkey = "${fieldKey}";`,
    "// 每个被探测实例必须拥有独立回波 modsig；探测波 modsig 在同一塔台覆盖帧内是共享的，不能作为回波实例键。",
    "var echoModSig = Agent.event.self_id;",
    "var sensorLocation = Location(sensorLon,sensorLat,sensorHgt,sensorRef,0);",
    "if (eventType == \"2\")",
    "{",
    "    if (Agent.smd_exists(echoModSig)) { Agent.smd_set_status(echoModSig, E_SMD_CTRL_OPTION_RECYCLE); }",
    "    return;",
    "}",
    "if (eventType != \"1\" && eventType != \"3\") { return; }",
    "// smd_create 返回实例级回波句柄；使用返回句柄定向，REMOVE 则按 self_id 回收同一回波。",
    "var ret = Agent.smd_create(fldkey, echoModSig, E_FMD_WKMD_REFLECTION_);",
    "if (ret != 0) { Agent.smd_orient(ret, sensorLocation, Agent.event.abdist, E_FMD_WKMD_REFLECTION_); }"
  ];
}

function ensureReflectionField(agent, profile, templateField) {
  if (reflectionField(agent)) {
    return reflectionField(agent);
  }
  const field = deepCopy(templateField);
  field.fldmdName = "目标回波";
  field.fldmdNameI18n = "Target echo";
  field.fldmdkwd = `runtime_target_echo_${agent.agentKeyword || agent._id}`;
  field.fldmdkey = profile.fieldKey;
  field.passive = false;
  field.smds = field.smds || [];
  if (field.smds.length !== 1) {
    throw new Error(`Echo field template is ambiguous for ${agent._id}`);
  }
  field.smds[0].fldid = profile.fieldKey;
  field.smds[0].modsig = profile.modsig;
  field.smds[0].mode = 999;
  field.smds[0].frqusage = 1;
  field.smds[0].radius = 200000;
  field.smds[0].dazm = 360;
  field.smds[0].dpch = 155;
  agent.fldmds = agent.fldmds || [];
  agent.fldmds.push(field);
  return field;
}

function upsertReflectionOoda(agent, fieldKey) {
  agent.oodas = agent.oodas || [];
  let ooda = agent.oodas.find(isReflectionOoda);
  if (!ooda) {
    ooda = {
      scriptId: `ooda_runtime_target_echo_${agent._id}`,
      oodaName: "异阵营目标回波",
      oodaNameI18n: "Opposing target echo",
      scriptLang: 0,
      oodaVersion: 0,
      oodaActivated: true,
      oodaUsageFilter: 8,
      oodaScript: [],
      scriptTalk: [],
      oodaDesc: "为异阵营探测源生成实例级回波，供发现目标链路使用。"
    };
    agent.oodas.push(ooda);
  }
  const expectedScript = canonicalReflectionScript(fieldKey);
  if (EJSON.stringify(ooda.oodaScript || []) !== EJSON.stringify(expectedScript) || !ooda.oodaActivated) {
    ooda.oodaScript = expectedScript;
    ooda.oodaActivated = true;
    ooda.oodaUsageFilter = 8;
    ooda.oodaVersion = Number(ooda.oodaVersion || 0) + 1;
    return true;
  }
  return false;
}

const simulation = requireDocument(db.Simulation, simulationId);
const patternIds = (simulation.runningPatterns || []).map(item => item.patternSigRef);
const patterns = db.AgentRunningPattern.find({_id: {$in: patternIds}}).toArray();
if (patterns.length !== patternIds.length) {
  throw new Error(`Expected ${patternIds.length} running patterns, found ${patterns.length}`);
}

const agentKeys = [...new Set(patterns.flatMap(pattern =>
  (pattern.patternAgents || []).map(agent => agent.agentKey)
))];
const agents = db.Agent.find({_id: {$in: agentKeys}}).toArray();
if (agents.length !== agentKeys.length) {
  throw new Error(`Expected ${agentKeys.length} Agent templates, found ${agents.length}`);
}

const blueAgents = db.Agent.find({_id: {$in: blueAgentIds}}).toArray();
if (blueAgents.length !== blueAgentIds.length) {
  throw new Error(`Expected ${blueAgentIds.length} blue target templates, found ${blueAgents.length}`);
}
const affectedBefore = agents.filter(agent =>
  (agent.oodas || []).some(ooda => requiresFriendlyGuard(ooda))
);
db.LavicConfigBackups.updateOne(
  {_id: backupId},
  {$setOnInsert: {
    createdAt: new Date(),
    simulationId,
    agents: affectedBefore.map(deepCopy)
  }},
  {upsert: true}
);
db.LavicConfigBackups.updateOne(
  {_id: multiTargetBackupId},
  {$setOnInsert: {
    createdAt: new Date(),
    simulationId,
    agents: blueAgents.map(deepCopy)
  }},
  {upsert: true}
);

let updatedAgents = 0;
let updatedOodas = 0;
const reflectionTemplate = reflectionField(
  blueAgents.find(agent => agent._id === "AGENTKEY_234267185500610560")
);
if (!reflectionTemplate) {
  throw new Error("Mirage reflection field template is missing");
}

for (const agent of blueAgents) {
  let changed = false;
  const profile = requiredRootEchoProfiles.get(agent._id);
  if (profile && !reflectionField(agent)) {
    ensureReflectionField(agent, profile, reflectionTemplate);
    changed = true;
  }
  const reflectionOoda = (agent.oodas || []).find(isReflectionOoda);
  const fieldKey = reflectionFieldKey(agent, reflectionOoda);
  if (!fieldKey) {
    throw new Error(`Missing reflection field key for ${agent._id}`);
  }
  if (upsertReflectionOoda(agent, fieldKey)) {
    changed = true;
    updatedOodas += 1;
  }
  if (changed) {
    db.Agent.replaceOne({_id: agent._id}, agent);
    updatedAgents += 1;
  }
}

// Explosion OODAs use the same A-side IFF convention but are independent of
// target discovery. Keep their friendly-fire guard without rewriting damage logic.
for (const agent of agents) {
  let changed = false;
  for (const ooda of agent.oodas || []) {
    if (!isExplosionOoda(ooda)) continue;
    const text = (ooda.oodaScript || []).map(String).join("\n");
    if (text.includes("Agent.event.a_iffcode") &&
        (text.includes("Agent.event.self_iffcode") || text.includes("Agent._iffcode()")) &&
        text.includes("return")) {
      continue;
    }
    ooda.oodaScript = ooda.oodaScript || [];
    ooda.oodaScript.unshift("if (Agent.event.a_iffcode == Agent.event.self_iffcode) { return; }");
    ooda.oodaScript.unshift("// 同阵营命中域事件不触发毁伤。");
    ooda.oodaVersion = Number(ooda.oodaVersion || 0) + 1;
    updatedOodas += 1;
    changed = true;
  }
  if (changed && !blueAgentIds.includes(agent._id)) {
    db.Agent.replaceOne({_id: agent._id}, agent);
    updatedAgents += 1;
  }
}

const checkedAgents = db.Agent.find({_id: {$in: blueAgentIds}}).toArray();
const missing = [];
let reflectionOodas = 0;
for (const agent of checkedAgents) {
  const field = reflectionField(agent);
  const ooda = (agent.oodas || []).find(isReflectionOoda);
  const script = (ooda?.oodaScript || []).map(String).join("\n");
  reflectionOodas += ooda ? 1 : 0;
  if (!field || !ooda || !ooda.oodaActivated ||
      !script.includes("parse_object_to_string(sensorIff) == Agent._iffcode()") ||
      !script.includes("var echoModSig = Agent.event.self_id;") ||
      !script.includes("Agent.smd_orient(ret, sensorLocation") ||
      script.includes("var echoModSig = Agent.event.modsig;") ||
      script.includes("Agent.smd_orient(Agent.event.modsig")) {
    missing.push(agent._id);
  }
}
if (missing.length > 0) {
  throw new Error(`Canonical multi-target echo missing from: ${missing.join(", ")}`);
}

print(EJSON.stringify({
  simulationId,
  patternCount: patternIds.length,
  agentTemplateCount: agentKeys.length,
  blueTargetTemplateCount: blueAgentIds.length,
  reflectionOodas,
  updatedAgents,
  updatedOodas,
  validation: "all blue target templates emit instance-owned opposing echoes and reject same-IFF events"
}, null, 2));
MONGO_JS
