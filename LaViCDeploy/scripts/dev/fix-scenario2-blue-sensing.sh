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
const mirageAgentId = "AGENTKEY_234267185500610560";
const mpqAgentId = "AGENTKEY_234267185755807744";
const ecsAgentId = "AGENTKEY_234267186273542144";
const mimAgentId = "AGENTKEY_234267186140504064";
const tc1AgentId = "AGENTKEY_234267186598862848";
const supportAgentIds = [
  "AGENTKEY_234267185848737792", // M901 launcher
  "AGENTKEY_234267186371190784", // M167 gun
  "AGENTKEY_234267187107160064", // EPP power trailer
  "AGENTKEY_234267187813638144"  // Humvee
];
const blueAgentIds = [
  mirageAgentId, // Mirage 2000-5
  mpqAgentId,
  "AGENTKEY_234267185848737792", // M901
  "AGENTKEY_234267186140504064", // MIM-104D
  ecsAgentId,
  "AGENTKEY_234267186371190784", // M167
  tc1AgentId,
  "AGENTKEY_234267187107160064", // EPP
  "AGENTKEY_234267187813638144"  // Humvee
];

const searchFieldKey = "field_227361330114539520";
const searchModsig = "227361330114543616";
const hitSignatureFieldKey = "field_234300000000000081";
const hitSignatureModsig = "234300000000000082";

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

function setAction(agent, keyword, patch) {
  const index = (agent.axns || []).findIndex(action => action.axnKeyword === keyword);
  if (index < 0) {
    throw new Error(`Missing action ${keyword} on ${agent._id}`);
  }
  Object.assign(agent.axns[index], patch);
}

function upsertAction(agent, keyword, definition) {
  agent.axns = agent.axns || [];
  const index = agent.axns.findIndex(action => action.axnKeyword === keyword);
  if (index >= 0) {
    agent.axns[index] = definition;
  } else {
    agent.axns.push(definition);
  }
}

function upsertOoda(agent, scriptId, definition) {
  agent.oodas = agent.oodas || [];
  const index = agent.oodas.findIndex(ooda => ooda.scriptId === scriptId);
  if (index >= 0) {
    agent.oodas[index] = definition;
  } else {
    agent.oodas.push(definition);
  }
}

const suppressionStateVarDefs = [
  {
    varKeyword: "radarScanState",
    varSig: "radarScanState",
    varName: "Radar scan state",
    varNameI18n: "雷达扫描状态",
    i18nLabels: [],
    varType: "String",
    stdCode: "",
    varSchema: {},
    varDefault: ["search"],
    access: 0,
    varDecorator: "",
    varDecoratorSettings: {}
  },
  {
    varKeyword: "suppressionSourceAgentId",
    varSig: "suppressionSourceAgentId",
    varName: "Suppression source agent ID",
    varNameI18n: "压制源实例ID",
    i18nLabels: [],
    varType: "String",
    stdCode: "",
    varSchema: {},
    varDefault: ["0"],
    access: 0,
    varDecorator: "",
    varDecoratorSettings: {}
  }
];

function ensureVariable(document, vardef) {
  document.vardefs = document.vardefs || [];
  if (!document.vardefs.some(item => item.varKeyword === vardef.varKeyword || item.varSig === vardef.varSig)) {
    document.vardefs.push(deepCopy(vardef));
  }
  document.varpool = document.varpool || [];
  if (!document.varpool.some(item => item.varSig === vardef.varSig)) {
    document.varpool.push({varSig: vardef.varSig, varData: deepCopy(vardef.varDefault)});
  }
}

const simulation = requireDocument(db.Simulation, simulationId);
const agentsBefore = db.Agent.find({_id: {$in: blueAgentIds}}).toArray();
if (agentsBefore.length !== blueAgentIds.length) {
  throw new Error(`Expected ${blueAgentIds.length} blue Agent templates, found ${agentsBefore.length}`);
}
const instancesBefore = db.AgentInstance.find({agentKey: {$in: blueAgentIds}}).toArray();

// Preserve one immutable pre-fix snapshot so the database change remains recoverable.
db.LavicConfigBackups.updateOne(
  {_id: "scenario2-blue-sensing-before-20260916"},
  {$setOnInsert: {
    createdAt: new Date(),
    simulation: deepCopy(simulation),
    agents: deepCopy(agentsBefore),
    instances: deepCopy(instancesBefore)
  }},
  {upsert: true}
);

const sensingBackup = requireDocument(
  db.LavicConfigBackups,
  "scenario2-blue-sensing-before-20260916"
);
const sensingBackupAgents = new Map(
  (sensingBackup.agents || []).map(agent => [agent._id, agent])
);

function restoreSensingDefinition(agentId) {
  const agent = requireDocument(db.Agent, agentId);
  const backupAgent = sensingBackupAgents.get(agentId);
  if (!backupAgent) {
    throw new Error(`Missing sensing backup for ${agentId}`);
  }

  const currentReflectionFields = (agent.fldmds || []).filter(field =>
    (field.smds || []).some(smd => smd.mode === 999 || smd.frqusage === 1)
  );
  agent.fldmds = deepCopy(backupAgent.fldmds || []);
  for (const field of currentReflectionFields) {
    if (!agent.fldmds.some(item => item.fldmdkey === field.fldmdkey)) {
      agent.fldmds.push(deepCopy(field));
    }
  }
  const backupUsage8Oodas = (backupAgent.oodas || [])
    .filter(ooda => ooda.oodaUsageFilter === 8);
  for (const ooda of backupUsage8Oodas) {
    if (!(agent.oodas || []).some(item => item.scriptId === ooda.scriptId)) {
      upsertOoda(agent, ooda.scriptId, deepCopy(ooda));
    }
  }
  db.Agent.replaceOne({_id: agentId}, agent);
}

const mpq = requireDocument(db.Agent, mpqAgentId);
for (const vardef of suppressionStateVarDefs) {
  ensureVariable(mpq, vardef);
}
const originalSearchField = (mpq.fldmds || []).find(field => field.fldmdkey === searchFieldKey);
if (!originalSearchField || !Array.isArray(originalSearchField.smds) || originalSearchField.smds.length !== 1) {
  throw new Error("MPQ-65 search field is missing or ambiguous");
}
const mpqReflectionFields = (mpq.fldmds || []).filter(field =>
  (field.smds || []).some(smd => smd.mode === 999 || smd.frqusage === 1)
);

const searchField = deepCopy(originalSearchField);
searchField.fldmdName = "搜索扇区";
searchField.fldmdNameI18n = "Search sector";
searchField.fldmdkwd = "mpq65_search_sector";
searchField.fldmdkey = searchFieldKey;
searchField.passive = true;
searchField.smds[0].fldid = searchFieldKey;
searchField.smds[0].modsig = searchModsig;
searchField.smds[0].mode = 0;
searchField.smds[0].radius = 113333;
searchField.smds[0].dazm = 120;
searchField.smds[0].dpch = 155;
searchField.smds[0].pitch = 0;
searchField.smds[0].azimuth = 255;
searchField.smds[0].frqusage = 8;

// Keep a body-sized spatial signature alive while the radar search sector is
// sleeping under EW suppression.  Spatial hit detection needs the target to
// remain represented as a sensor entity.  The SPACEOVLP usage is not a radar
// detection usage, is not rendered as a sensing sector, and cannot enter the
// usage=8 tracking OODA below.
const hitSignatureField = deepCopy(searchField);
hitSignatureField.fldmdName = "目标命中标识";
hitSignatureField.fldmdNameI18n = "Target hit signature";
hitSignatureField.fldmdkwd = "mpq65_hit_signature";
hitSignatureField.fldmdkey = hitSignatureFieldKey;
hitSignatureField.passive = true;
hitSignatureField.smds[0].fldid = hitSignatureFieldKey;
hitSignatureField.smds[0].modsig = hitSignatureModsig;
hitSignatureField.smds[0].mode = 0;
hitSignatureField.smds[0].radius = 20;
hitSignatureField.smds[0].dazm = 360;
hitSignatureField.smds[0].dpch = 155;
hitSignatureField.smds[0].pitch = 0;
hitSignatureField.smds[0].azimuth = 0;
hitSignatureField.smds[0].frqusage = 253;
hitSignatureField.smds[0].wavesndrcv = 0;
hitSignatureField.smds[0].pwr_watts = 0;

mpq.fldmds = [searchField, hitSignatureField, ...mpqReflectionFields];

setAction(mpq, "ScanAndTrack", {
  axnVersion: 4,
  axnActivated: true,
  axnRunningPlan: 200,
  axnScript: [
    `var searchFldkey = "${searchFieldKey}";`,
    `var searchModsig = ${searchModsig};`,
    "var radarOperational = Agent.variables[\"radarOperational\"].get();",
    "var ewSuppressed = Agent.variables[\"ewSuppressed\"].get();",
    "if (radarOperational != 1.0 || ewSuppressed == 1.0)",
    "{",
    "    if (radarOperational != 1.0) { Agent.variables[\"radarScanState\"].set(\"offline\"); }",
    "    else { Agent.variables[\"radarScanState\"].set(\"sleep\"); }",
    "    Agent.smd_orient(searchFldkey, searchModsig, Agent._attitude(), E_FMD_WKMD____SLEEP___);",
    "    return;",
    "}",
    "var targetId = Agent.variables[\"radarTargetId\"].get();",
    "if (targetId != \"\" && targetId != \"0\")",
    "{",
    "    Agent.variables[\"radarScanState\"].set(\"track\");",
    "    var targetLocation = Agent.variables[\"radarTargetLocation\"].get();",
    "    Agent.smd_orient(to_uint64(targetId), searchFldkey, searchModsig, targetLocation, -1, E_FMD_WKMD_COARSETRACK);",
    "    return;",
    "}",
    "Agent.variables[\"radarScanState\"].set(\"search\");",
    "var scanAzimuth = Agent.variables[\"radarScanAzimuth\"].get();",
    "if (Agent.variables[\"radarScanInitialized\"].get() != 1.0)",
    "{",
    "    scanAzimuth = Agent._attitude().azimuth;",
    "    Agent.variables[\"radarScanInitialized\"].set(1.0);",
    "}",
    "Agent.smd_orient(searchFldkey, searchModsig, Attitude(0.0, 0.0, scanAzimuth), E_FMD_WKMD___SEARCH___);",
    "scanAzimuth = scanAzimuth + 4.0;",
    "if (scanAzimuth >= 360.0) { scanAzimuth = scanAzimuth - 360.0; }",
    "Agent.variables[\"radarScanAzimuth\"].set(scanAzimuth);"
  ],
  scriptTalk: [
    "120度扇区无目标时扫描；感知到目标后停止扫描并直接转向、跟随目标。"
  ],
  axnDesc: "单一120度扇区在搜索和跟踪间切换；目标状态完全由usage=8 OODA事件驱动。"
});

setAction(mpq, "GuideTargets", {
  axnVersion: 2,
  axnScript: [
    "if (Agent.variables[\"radarOperational\"].get() != 1.0 || Agent.variables[\"ewSuppressed\"].get() == 1.0) { return; }",
    ...(mpq.axns.find(action => action.axnKeyword === "GuideTargets").axnScript || [])
      .filter((line, index) => index !== 0 || !String(line).includes("radarOperational"))
  ]
});

upsertOoda(mpq, "ooda_mpq65_track_20260915", {
  scriptId: "ooda_mpq65_track_20260915",
  oodaName: "雷达搜索与跟踪闭环",
  oodaNameI18n: "Radar search and track closure",
  scriptLang: 0,
  oodaVersion: 4,
  oodaActivated: true,
  oodaUsageFilter: 8,
  oodaScript: [
    "var eventType = parse_object_to_string(Agent.event.event_type);",
    "var fieldId = parse_object_to_string(Agent.event.field);",
    "var sensorId = parse_object_to_string(Agent.event.aid);",
    "var sensedId = parse_object_to_string(Agent.event.bid);",
    "var trackedId = Agent.variables[\"radarTargetId\"].get();",
    "if (sensorId != parse_object_to_string(Agent.event.self_id)) { return; }",
    "if (fieldId != \"0\") { return; }",
    "if (eventType == \"2\")",
    "{",
    "    if (fieldId == \"0\" && trackedId == sensedId)",
    "    {",
    "        Agent.variables[\"radarTargetId\"].set(\"0\");",
    "        Agent.variables[\"radarTargetLocation\"].set(Location(0.0, 0.0, 0.0, 1, 0.0));",
    "    }",
    "    return;",
    "}",
    "if (eventType != \"1\" && eventType != \"3\") { return; }",
    "if (sensedId == parse_object_to_string(Agent.event.self_id)) { return; }",
    "if (parse_object_to_string(Agent.event.b_iffcode) == Agent._iffcode()) { return; }",
    "if (trackedId != \"\" && trackedId != \"0\" && trackedId != sensedId) { return; }",
    "Agent.variables[\"radarTargetId\"].set(sensedId);",
    "Agent.variables[\"radarTargetLocation\"].set(Location(Agent.event.blon, Agent.event.blat, Agent.event.bhgt, Agent.event.bref, 0.0));"
  ],
  scriptTalk: [
    "扇区ADD/UPDATE选定并刷新目标；同一扇区REMOVE释放目标并恢复扫描。"
  ],
  oodaDesc: "仅接收aid=self的本雷达usage=8事件，并使用bid及B端位置完成搜索、跟踪与丢失闭环。"
});

upsertOoda(mpq, "ooda_mpq65_ew_suppression_20260916", {
  scriptId: "ooda_mpq65_ew_suppression_20260916",
  oodaName: "雷达电子压制状态",
  oodaNameI18n: "Radar electronic suppression state",
  scriptLang: 0,
  oodaVersion: 3,
  oodaActivated: true,
  oodaUsageFilter: 3,
  oodaScript: [
    "var eventType = parse_object_to_string(Agent.event.event_type);",
    "var selfId = parse_object_to_string(Agent.event.self_id);",
    "var suppressorId = parse_object_to_string(Agent.event.aid);",
    "var suppressorIff = Agent.event.a_iffcode;",
    "if (suppressorId == selfId)",
    "{",
    "    suppressorId = parse_object_to_string(Agent.event.bid);",
    "    suppressorIff = Agent.event.b_iffcode;",
    "}",
    "if (suppressorId == selfId || suppressorId == \"0\") { return; }",
    "if (eventType == \"2\")",
    "{",
    "    if (Agent.variables[\"suppressionSourceAgentId\"].get() != suppressorId) { return; }",
    "    Agent.variables[\"ewSuppressed\"].set(0.0);",
    "    Agent.variables[\"suppressionSourceAgentId\"].set(\"0\");",
    "    Agent.variables[\"radarScanState\"].set(\"search\");",
    "    Agent.variables[\"radarScanInitialized\"].set(0.0);",
    `    Agent.smd_orient("${searchFieldKey}",${searchModsig},Agent._attitude(),E_FMD_WKMD___SEARCH___);`,
    "    return;",
    "}",
    "if (eventType != \"1\" && eventType != \"3\") { return; }",
    "if (parse_object_to_string(suppressorIff) == Agent._iffcode()) { return; }",
    "Agent.variables[\"ewSuppressed\"].set(1.0);",
    "Agent.variables[\"suppressionSourceAgentId\"].set(suppressorId);",
    "Agent.variables[\"radarScanState\"].set(\"sleep\");",
    "Agent.variables[\"radarTargetId\"].set(\"0\");",
    "Agent.variables[\"radarTargetLocation\"].set(Location(0.0, 0.0, 0.0, 1, 0.0));",
    "Agent.variables[\"radarScanInitialized\"].set(0.0);",
    `Agent.smd_orient("${searchFieldKey}",${searchModsig},Agent._attitude(),E_FMD_WKMD____SLEEP___);`
  ],
  scriptTalk: [
    "usage=3 ADD/UPDATE关闭搜索和跟踪；REMOVE解除压制并从机头方向恢复扫描。"
  ],
  oodaDesc: "电子压制状态仅由usage=3 OODA事件驱动，不计算额外距离。"
});

db.Agent.replaceOne({_id: mpqAgentId}, mpq);
for (const instance of instancesBefore.filter(item => item.agentKey === mpqAgentId)) {
  for (const vardef of suppressionStateVarDefs) {
    ensureVariable(instance, vardef);
  }
  db.AgentInstance.replaceOne({_id: instance._id}, instance);
}

// Restore the sensing definitions that an earlier version of this repair
// script incorrectly erased. Keep later hit/recycle OODAs and restore only the
// usage=8 echo-generation OODAs from the immutable pre-fix snapshot.
for (const agentId of [ecsAgentId, ...supportAgentIds]) {
  restoreSensingDefinition(agentId);
}

// Keep every blue sensing field, and reduce only usage=8 detection radius.
// Echo (usage=1), suppression (usage=3), and hit/proximity-fuze (usage=9/253)
// are distinct behaviors and remain unchanged.
const blueUsage8Radii = new Map([
  [mirageAgentId, 133333],
  [ecsAgentId, 53333],
  ["AGENTKEY_234267185848737792", 333], // M901 launcher
  [mimAgentId, 2000],
  ["AGENTKEY_234267186371190784", 333], // M167 gun
  [tc1AgentId, 2000],
  ["AGENTKEY_234267187107160064", 333], // EPP power trailer
  ["AGENTKEY_234267187813638144", 333]  // Humvee
]);
for (const [agentId, radius] of blueUsage8Radii) {
  const agent = requireDocument(db.Agent, agentId);
  for (const field of agent.fldmds || []) {
    for (const smd of field.smds || []) {
      if (smd.frqusage === 8) {
        smd.radius = radius;
      }
    }
  }
  db.Agent.replaceOne({_id: agentId}, agent);
}

// ECS consumes its local detections through these original actions. They were
// disabled together with its field and must be active after restoration.
const ecs = requireDocument(db.Agent, ecsAgentId);
for (const keyword of ["UpdateTargets", "GuideTargets"]) {
  const action = (ecs.axns || []).find(item => item.axnKeyword === keyword);
  if (action) {
    action.axnActivated = true;
  }
}
db.Agent.replaceOne({_id: ecsAgentId}, ecs);

// The Mirage radar sector follows the airframe attitude and is explicitly kept
// in SEARCH mode. This avoids leaving only its passive echo signature running.
const mirage = requireDocument(db.Agent, mirageAgentId);
upsertAction(mirage, "ForwardSensing", {
  scriptId: "action_blue_mirage_forward_sensing_20260918",
  axnKeyword: "ForwardSensing",
  axnName: "机头方向感知",
  axnNameI18n: "Forward sensing",
  i18nLabels: [],
  axnIcon: "",
  vardefs: [],
  scriptLang: 0,
  axnVersion: 2,
  axnActivated: true,
  axnRunningPlan: 200,
  axnAsync: false,
  axnRunningConds: [],
  axnScript: [
    "var fldkey = \"field_226795895930937346\";",
    "var tmplmodsig = 226795895930949632;",
    "Agent.smd_scale_radius(fldkey, tmplmodsig, 133333);",
    "Agent.smd_orient(fldkey, tmplmodsig, Agent._attitude(), E_FMD_WKMD___SEARCH___);"
  ],
  axnViewDetails: "",
  scriptTalk: ["普通雷达持续保持在机头方向。"],
  actionTypeOODA: false,
  axnDesc: "感知域每次恢复模板半径后跟随机头朝向，不使用目标距离缩放。",
  access: 0
});
db.Agent.replaceOne({_id: mirageAgentId}, mirage);

// Remove radar-only state that was accidentally copied onto the Humvee template and instances.
const humveeId = "AGENTKEY_234267187813638144";
const radarOnlyVars = new Set(["isRadarEmitter", "ewSuppressed", "radarOperational"]);
const humvee = requireDocument(db.Agent, humveeId);
humvee.vardefs = (humvee.vardefs || []).filter(variable => !radarOnlyVars.has(variable.varSig));
humvee.varpool = (humvee.varpool || []).filter(variable => !radarOnlyVars.has(variable.varSig));
db.Agent.replaceOne({_id: humveeId}, humvee);
for (const instance of db.AgentInstance.find({agentKey: humveeId}).toArray()) {
  instance.vardefs = (instance.vardefs || []).filter(variable => !radarOnlyVars.has(variable.varSig));
  instance.varpool = (instance.varpool || []).filter(variable => !radarOnlyVars.has(variable.varSig));
  db.AgentInstance.replaceOne({_id: instance._id}, instance);
}

// MIM-104D and TC-1 use the same usage=9 proximity-fuze behavior; keep their labels consistent.
const tc1 = requireDocument(db.Agent, tc1AgentId);
const tc1Explosion = (tc1.fldmds || []).find(field =>
  (field.smds || []).some(smd => smd.frqusage === 9)
);
if (!tc1Explosion) {
  throw new Error("TC-1 usage=9 explosion field is missing");
}
tc1Explosion.fldmdName = "爆炸/近炸域";
tc1Explosion.fldmdNameI18n = "Explosion / proximity-fuze field";
db.Agent.replaceOne({_id: tc1AgentId}, tc1);

// Make scenario-level orientation overrides agree with their running-pattern source.
const blueAgentIdSet = new Set(blueAgentIds);
let correctedAzimuths = 0;
for (const runningPattern of simulation.runningPatterns || []) {
  const pattern = requireDocument(db.AgentRunningPattern, runningPattern.patternSigRef);
  const baseByInstance = new Map(
    (pattern.patternAgents || [])
      .filter(agent => blueAgentIdSet.has(agent.agentKey))
      .map(agent => [String(agent.agentId), agent.azimuth])
  );
  for (const update of runningPattern.patternAgentUpdates || []) {
    const baseAzimuth = baseByInstance.get(String(update.patternAgentInstId));
    if (baseAzimuth !== undefined && update.patternAgentAzimuth !== baseAzimuth) {
      update.patternAgentAzimuth = baseAzimuth;
      correctedAzimuths += 1;
    }
  }
}
db.Simulation.replaceOne({_id: simulationId}, simulation);

const mpqAfter = requireDocument(db.Agent, mpqAgentId);
const mpqTrackOoda = (mpqAfter.oodas || []).find(ooda =>
  ooda.scriptId === "ooda_mpq65_track_20260915"
);
const mpqSearchAfter = (mpqAfter.fldmds || []).find(field => field.fldmdkey === searchFieldKey);
const mpqHitSignatureAfter = (mpqAfter.fldmds || []).find(field =>
  field.fldmdkey === hitSignatureFieldKey
);
const validation = {
  mpqFields: (mpqAfter.fldmds || []).map((field, index) => ({
    index,
    name: field.fldmdName,
    key: field.fldmdkey,
    mode: field.smds[0].mode,
    usage: field.smds[0].frqusage,
    radius: field.smds[0].radius,
    dazm: field.smds[0].dazm,
    azimuth: field.smds[0].azimuth
  })),
  mpqOodaUsages: (mpqAfter.oodas || [])
    .filter(ooda => ooda.oodaActivated)
    .map(ooda => `${ooda.scriptId}:${ooda.oodaUsageFilter}`),
  mpqTrackOoda: {
    version: mpqTrackOoda?.oodaVersion,
    requiresOwnSensor: (mpqTrackOoda?.oodaScript || []).some(line =>
      line.includes("sensorId != parse_object_to_string(Agent.event.self_id)")
    ),
    targetUsesBid: (mpqTrackOoda?.oodaScript || []).some(line =>
      line.includes("sensedId = parse_object_to_string(Agent.event.bid)")
    )
  },
  ecsFieldCount: (requireDocument(db.Agent, ecsAgentId).fldmds || []).length,
  supportFieldCounts: Object.fromEntries(supportAgentIds.map(agentId => [
    agentId,
    (requireDocument(db.Agent, agentId).fldmds || []).length
  ])),
  supportUsage8OodaCounts: Object.fromEntries(supportAgentIds.map(agentId => [
    agentId,
    (requireDocument(db.Agent, agentId).oodas || [])
      .filter(ooda => ooda.oodaUsageFilter === 8 && ooda.oodaActivated).length
  ])),
  ecsActionsActive: ["UpdateTargets", "GuideTargets"].every(keyword =>
    (requireDocument(db.Agent, ecsAgentId).axns || [])
      .some(action => action.axnKeyword === keyword && action.axnActivated)
  ),
  mirageForwardSensing: (() => {
    const action = (requireDocument(db.Agent, mirageAgentId).axns || [])
      .find(item => item.axnKeyword === "ForwardSensing");
    return {
      active: action?.axnActivated,
      version: action?.axnVersion,
      restoresTemplateRadius: (action?.axnScript || []).some(line =>
        line.includes("Agent.smd_scale_radius(fldkey, tmplmodsig, 133333)")
      ),
      followsAttitude: (action?.axnScript || []).some(line =>
        line.includes("Agent.smd_orient(fldkey, tmplmodsig, Agent._attitude()")
      ),
      usesTargetDistance: (action?.axnScript || []).some(line =>
        line.includes("abdist") || line.includes("targetLocation")
      )
    };
  })(),
  blueSensingRadii: Object.fromEntries([mpqAgentId, ...blueUsage8Radii.keys()].map(agentId => [
    agentId,
    (requireDocument(db.Agent, agentId).fldmds || [])
      .flatMap(field => field.fldmdkey === hitSignatureFieldKey ? [] : (field.smds || []))
      .filter(smd => smd.frqusage === 8)
      .map(smd => smd.radius)
  ])),
  tc1ExplosionName: tc1Explosion.fldmdName,
  correctedAzimuths
};

if (validation.mpqFields.filter(field => field.usage !== 1).length !== 2 ||
    mpqSearchAfter?.smds?.[0]?.frqusage !== 8 ||
    mpqHitSignatureAfter?.smds?.[0]?.frqusage !== 253 ||
    mpqHitSignatureAfter?.smds?.[0]?.radius !== 20 ||
    mpqHitSignatureAfter?.smds?.[0]?.mode !== 0 ||
    mpqHitSignatureAfter?.smds?.[0]?.wavesndrcv !== 0 ||
    validation.mpqTrackOoda.version !== 4 ||
    !validation.mpqTrackOoda.requiresOwnSensor ||
    !validation.mpqTrackOoda.targetUsesBid ||
    (requireDocument(db.Agent, ecsAgentId).fldmds || [])
      .flatMap(field => field.smds || [])
      .filter(smd => smd.frqusage === 8).length !== 1 ||
    Object.values(validation.supportFieldCounts).some(count => count < 2) ||
    Object.values(validation.supportUsage8OodaCounts).some(count => count < 1) ||
    !validation.ecsActionsActive ||
    !validation.mirageForwardSensing.active ||
    validation.mirageForwardSensing.version !== 2 ||
    !validation.mirageForwardSensing.restoresTemplateRadius ||
    !validation.mirageForwardSensing.followsAttitude ||
    validation.mirageForwardSensing.usesTargetDistance ||
    validation.mpqFields[0].radius !== 113333 ||
    EJSON.stringify(validation.blueSensingRadii) !== EJSON.stringify({
      [mpqAgentId]: [113333],
      [mirageAgentId]: [133333],
      [ecsAgentId]: [53333],
      ["AGENTKEY_234267185848737792"]: [333],
      [mimAgentId]: [2000],
      ["AGENTKEY_234267186371190784"]: [333],
      [tc1AgentId]: [2000],
      ["AGENTKEY_234267187107160064"]: [333],
      ["AGENTKEY_234267187813638144"]: [333]
    }) ||
    validation.tc1ExplosionName !== "爆炸/近炸域") {
  throw new Error(`Post-update validation failed: ${EJSON.stringify(validation)}`);
}

print(EJSON.stringify(validation, null, 2));
MONGO_JS
