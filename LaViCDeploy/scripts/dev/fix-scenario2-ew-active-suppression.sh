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
const ewAgentId = "AGENTKEY_234267187346759680";
const mpq65AgentId = "AGENTKEY_234267185755807744";
const sensingFieldKey = "field_227436559976189953";
const sensingModsig = "227436559976144896";
const suppressionFieldKey = "field_227439204153356289";
const suppressionModsig = "227439204153421824";
const radarSearchFieldKey = "field_227361330114539520";
const radarSearchModsig = "227361330114543616";
const hitLifecycleVar = "hitLifecycle";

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

function setAction(agent, keyword, definition) {
  agent.axns = agent.axns || [];
  const index = agent.axns.findIndex(action => action.axnKeyword === keyword);
  if (index >= 0) {
    agent.axns[index] = definition;
  } else {
    agent.axns.push(definition);
  }
}

function requireAction(agent, keyword) {
  const action = (agent.axns || []).find(item => item.axnKeyword === keyword);
  if (!action) {
    throw new Error(`Missing action ${keyword} on ${agent._id}`);
  }
  return action;
}

function requireOoda(agent, scriptId) {
  const ooda = (agent.oodas || []).find(item => item.scriptId === scriptId);
  if (!ooda) {
    throw new Error(`Missing OODA ${scriptId} on ${agent._id}`);
  }
  return ooda;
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

const ewAgent = requireDocument(db.Agent, ewAgentId);
const ewInstances = db.AgentInstance.find({agentKey: ewAgentId}).toArray();
const mpq65Agent = requireDocument(db.Agent, mpq65AgentId);
const mpq65Instances = db.AgentInstance.find({agentKey: mpq65AgentId}).toArray();
for (const vardef of suppressionStateVarDefs) {
  ensureVariable(mpq65Agent, vardef);
}

// Preserve one immutable pre-fix snapshot so this scenario mutation is recoverable.
db.LavicConfigBackups.updateOne(
  {_id: "scenario2-ew-active-suppression-before-20260917"},
  {$setOnInsert: {
    createdAt: new Date(),
    agent: deepCopy(ewAgent),
    instances: deepCopy(ewInstances)
  }},
  {upsert: true}
);

db.LavicConfigBackups.updateOne(
  {_id: "scenario2-mpq65-ew-suppression-direction-before-20260917"},
  {$setOnInsert: {
    createdAt: new Date(),
    agent: deepCopy(mpq65Agent),
    instances: deepCopy(mpq65Instances)
  }},
  {upsert: true}
);

setAction(ewAgent, "ActiveSuppression", {
  scriptId: "action_234310000000000001",
  axnKeyword: "ActiveSuppression",
  axnName: "主动压制",
  axnNameI18n: "主动压制",
  i18nLabels: [],
  axnIcon: "",
  vardefs: [
    {
      varKeyword: "targetId",
      varName: "targetId",
      varSig: "targetId",
      varNameI18n: "目标实例ID（与指定位置二选一）",
      i18nLabels: [],
      varType: "String",
      stdCode: "",
      varSchema: {},
      varDefault: ["0"],
      access: 1,
      varDecorator: "",
      varDecoratorSettings: {},
      varIndexCode: 0
    },
    {
      varKeyword: "longitude",
      varName: "longitude",
      varSig: "longitude",
      varNameI18n: "指定位置经度",
      i18nLabels: [],
      varType: "Number",
      stdCode: "",
      varSchema: {},
      varDefault: ["0"],
      access: 1,
      varDecorator: "",
      varDecoratorSettings: {},
      varIndexCode: 1
    },
    {
      varKeyword: "latitude",
      varName: "latitude",
      varSig: "latitude",
      varNameI18n: "指定位置纬度",
      i18nLabels: [],
      varType: "Number",
      stdCode: "",
      varSchema: {},
      varDefault: ["0"],
      access: 1,
      varDecorator: "",
      varDecoratorSettings: {},
      varIndexCode: 2
    },
    {
      varKeyword: "altitude",
      varName: "altitude",
      varSig: "altitude",
      varNameI18n: "指定位置高度",
      i18nLabels: [],
      varType: "Number",
      stdCode: "",
      varSchema: {},
      varDefault: ["0"],
      access: 1,
      varDecorator: "",
      varDecoratorSettings: {},
      varIndexCode: 3
    },
    {
      varKeyword: "reference",
      varName: "reference",
      varSig: "reference",
      varNameI18n: "高度参考系",
      i18nLabels: [],
      varType: "Integer",
      stdCode: "",
      varSchema: {},
      varDefault: ["1"],
      access: 0,
      varDecorator: "",
      varDecoratorSettings: {},
      varIndexCode: 4
    }
  ],
  scriptLang: 0,
  axnVersion: 2,
  axnActivated: true,
  axnRunningPlan: 0,
  axnAsync: false,
  axnRunningConds: ["return true;"],
  axnScript: [
    "var previousCommandMode = Agent.variables[\"activeSuppressionMode\"].get();",
    "var previousPersistentTargetId = Agent.variables[\"activeSuppressionTargetId\"].get();",
    "var effectiveTargetId = Agent.variables[\"targetid\"].get();",
    "var missileOverrideActive = previousCommandMode >= 2.0 && effectiveTargetId != previousPersistentTargetId;",
    "var requestedTargetId = targetId;",
    "var targetHandle = 0;",
    "var location = Location(longitude, latitude, altitude, reference, 0.0);",
    "var commandMode = 0.0;",
    "if (requestedTargetId != \"\" && requestedTargetId != \"0\")",
    "{",
    "    if (longitude == 0.0 && latitude == 0.0) { return; }",
    "    targetHandle = to_uint64(requestedTargetId);",
    "    commandMode = 2.0;",
    "}",
    "else",
    "{",
    "    if (longitude == 0.0 && latitude == 0.0) { return; }",
    "    requestedTargetId = \"0\";",
    "    targetHandle = Agent._id();",
    "    commandMode = 3.0;",
    "}",
    "Agent.variables[\"targetlocation\"].set(location);",
    "Agent.variables[\"activeSuppressionTargetId\"].set(requestedTargetId);",
    "Agent.variables[\"activeSuppressionMode\"].set(commandMode);",
    "if (missileOverrideActive) { return; }",
    "Agent.variables[\"targetid\"].set(requestedTargetId);",
    "Agent.variables[\"PointTo\"].set(location);",
    `Agent.smd_orient(targetHandle,"${sensingFieldKey}",${sensingModsig},location,-1,E_FMD_WKMD_REFLECTION_);`,
    `Agent.smd_orient(targetHandle,"${suppressionFieldKey}",${suppressionModsig},location,-1,E_FMD_WKMD_REFLECTION_);`
  ],
  axnViewDetails: [{axnViewName: "", axnViewKeyword: ""}],
  scriptTalk: [
    "目标ID或指定位置保存为持续压制目标；导弹优先压制期间只更新持续目标，不中断导弹压制。"
  ],
  actionTypeOODA: "",
  axnDesc: "主动指定电子压制方位。目标ID优先，动作面板自动附带实时位置；指定位置为固定方位。实际覆盖仍由usage=3事件判定。",
  access: 1
});

setAction(ewAgent, "exeSuppres", {
  ...requireAction(ewAgent, "exeSuppres"),
  axnVersion: 6,
  axnActivated: true,
  axnRunningPlan: 33,
  axnScript: [
    "var commandMode = Agent.variables[\"activeSuppressionMode\"].get();",
    "var targetId = Agent.variables[\"targetid\"].get();",
    "var persistentTargetId = Agent.variables[\"activeSuppressionTargetId\"].get();",
    "var emptyLocation = Location(0.0, 0.0, 0.0, 1, 0.0);",
    "if (commandMode == 2.0 && persistentTargetId != \"\" && persistentTargetId != \"0\")",
    "{",
    "    var persistentAgent = system_other_agent(to_uint64(persistentTargetId));",
    "    var persistentRecycled = persistentAgent._id() == 0;",
    `    if (!persistentRecycled) { persistentRecycled = persistentAgent._get_string_variable("${hitLifecycleVar}") == "recycled"; }`,
    "    if (persistentRecycled)",
    "    {",
    "        Agent.variables[\"activeSuppressionTargetId\"].set(\"0\");",
    "        Agent.variables[\"targetlocation\"].set(emptyLocation);",
    "        Agent.variables[\"suppresCommandStatus\"].set(0.0);",
    "        if (targetId == persistentTargetId)",
    "        {",
    "            Agent.variables[\"targetid\"].set(\"0\");",
    "            Agent.variables[\"PointTo\"].set(emptyLocation);",
    "            Agent.variables[\"activeSuppressionMode\"].set(0.0);",
    `            Agent.smd_orient(0,"${sensingFieldKey}",${sensingModsig},emptyLocation,-1,E_FMD_WKMD_REFLECTION_);`,
    `            Agent.smd_orient(0,"${suppressionFieldKey}",${suppressionModsig},emptyLocation,-1,E_FMD_WKMD_REFLECTION_);`,
    "            return;",
    "        }",
    "        commandMode = 4.0;",
    "        Agent.variables[\"activeSuppressionMode\"].set(commandMode);",
    "    }",
    "}",
    "if (commandMode == 4.0)",
    "{",
    "    if (targetId == \"\" || targetId == \"0\")",
    "    {",
    "        Agent.variables[\"targetid\"].set(\"0\");",
    "        Agent.variables[\"PointTo\"].set(emptyLocation);",
    "        Agent.variables[\"activeSuppressionTargetId\"].set(\"0\");",
    "        Agent.variables[\"targetlocation\"].set(emptyLocation);",
    "        Agent.variables[\"activeSuppressionMode\"].set(0.0);",
    "        Agent.variables[\"suppresCommandStatus\"].set(0.0);",
    `        Agent.smd_orient(0,"${sensingFieldKey}",${sensingModsig},emptyLocation,-1,E_FMD_WKMD_REFLECTION_);`,
    `        Agent.smd_orient(0,"${suppressionFieldKey}",${suppressionModsig},emptyLocation,-1,E_FMD_WKMD_REFLECTION_);`,
    "        return;",
    "    }",
    "    var priorityAgent = system_other_agent(to_uint64(targetId));",
    "    var priorityRecycled = priorityAgent._id() == 0;",
    `    if (!priorityRecycled) { priorityRecycled = priorityAgent._get_string_variable("${hitLifecycleVar}") == "recycled"; }`,
    "    if (priorityRecycled)",
    "    {",
    "        Agent.variables[\"targetid\"].set(\"0\");",
    "        Agent.variables[\"PointTo\"].set(emptyLocation);",
    "        Agent.variables[\"activeSuppressionTargetId\"].set(\"0\");",
    "        Agent.variables[\"targetlocation\"].set(emptyLocation);",
    "        Agent.variables[\"activeSuppressionMode\"].set(0.0);",
    "        Agent.variables[\"suppresCommandStatus\"].set(0.0);",
    `        Agent.smd_orient(0,"${sensingFieldKey}",${sensingModsig},emptyLocation,-1,E_FMD_WKMD_REFLECTION_);`,
    `        Agent.smd_orient(0,"${suppressionFieldKey}",${suppressionModsig},emptyLocation,-1,E_FMD_WKMD_REFLECTION_);`,
    "        return;",
    "    }",
    "}",
    "var targetHandle = 0;",
    "var location = Agent.variables[\"PointTo\"].get();",
    "if (commandMode == 3.0)",
    "{",
    "    targetHandle = Agent._id();",
    "}",
    "else if (targetId != \"\" && targetId != \"0\")",
    "{",
    "    targetHandle = to_uint64(targetId);",
    "}",
    `Agent.smd_orient(targetHandle,"${sensingFieldKey}",${sensingModsig},location,-1,E_FMD_WKMD_REFLECTION_);`,
    `Agent.smd_orient(targetHandle,"${suppressionFieldKey}",${suppressionModsig},location,-1,E_FMD_WKMD_REFLECTION_);`
  ],
  scriptTalk: [
    "每33毫秒使用targetid和PointTo转向；持续目标查询不到或已命中回收时取消压制并解除方向覆盖，恢复跟随机头航向。"
  ],
  axnDesc: "感知域与压制域统一转向。持续目标回收后按实例存在性或命中生命周期标识取消压制，不计算距离或超时。"
});

const sensingOoda = requireOoda(ewAgent, "ooda_227437157316227072");
sensingOoda.oodaVersion = 4;
sensingOoda.oodaScript = [
  "var eventType = parse_object_to_string(Agent.event.event_type);",
  "var selfId = parse_object_to_string(Agent.event.self_id);",
  "var sensedId = parse_object_to_string(Agent.event.aid);",
  "var sensedIff = Agent.event.a_iffcode;",
  "var sensedLon = Agent.event.alon;",
  "var sensedLat = Agent.event.alat;",
  "var sensedHgt = Agent.event.ahgt;",
  "var sensedRef = Agent.event.aref;",
  "if (sensedId == selfId)",
  "{",
  "    sensedId = parse_object_to_string(Agent.event.bid);",
  "    sensedIff = Agent.event.b_iffcode;",
  "    sensedLon = Agent.event.blon;",
  "    sensedLat = Agent.event.blat;",
  "    sensedHgt = Agent.event.bhgt;",
  "    sensedRef = Agent.event.bref;",
  "}",
  "if (sensedId == selfId || sensedId == \"0\") { return; }",
  "var effectiveTargetId = Agent.variables[\"targetid\"].get();",
  "var persistentTargetId = Agent.variables[\"activeSuppressionTargetId\"].get();",
  "var commandMode = Agent.variables[\"activeSuppressionMode\"].get();",
  "if (commandMode >= 2.0)",
  "{",
  "    if (eventType == \"2\")",
  "    {",
  "        if (effectiveTargetId != persistentTargetId && effectiveTargetId == sensedId)",
  "        {",
  "            if (commandMode == 4.0)",
  "            {",
  "                var emptyLocation = Location(0.0, 0.0, 0.0, 1, 0.0);",
  "                Agent.variables[\"targetid\"].set(\"0\");",
  "                Agent.variables[\"PointTo\"].set(emptyLocation);",
  "                Agent.variables[\"activeSuppressionTargetId\"].set(\"0\");",
  "                Agent.variables[\"targetlocation\"].set(emptyLocation);",
  "                Agent.variables[\"activeSuppressionMode\"].set(0.0);",
  "                Agent.variables[\"suppresCommandStatus\"].set(0.0);",
  `                Agent.smd_orient(0,"${sensingFieldKey}",${sensingModsig},emptyLocation,-1,E_FMD_WKMD_REFLECTION_);`,
  `                Agent.smd_orient(0,"${suppressionFieldKey}",${suppressionModsig},emptyLocation,-1,E_FMD_WKMD_REFLECTION_);`,
  "                return;",
  "            }",
  "            var restoreLocation = Agent.variables[\"targetlocation\"].get();",
  "            var restoreHandle = Agent._id();",
  "            if (persistentTargetId != \"\" && persistentTargetId != \"0\") { restoreHandle = to_uint64(persistentTargetId); }",
  "            Agent.variables[\"targetid\"].set(persistentTargetId);",
  "            Agent.variables[\"PointTo\"].set(restoreLocation);",
  "            Agent.variables[\"suppresCommandStatus\"].set(0.0);",
  `            Agent.smd_orient(restoreHandle,"${sensingFieldKey}",${sensingModsig},restoreLocation,-1,E_FMD_WKMD_REFLECTION_);`,
  `            Agent.smd_orient(restoreHandle,"${suppressionFieldKey}",${suppressionModsig},restoreLocation,-1,E_FMD_WKMD_REFLECTION_);`,
  "        }",
  "        return;",
  "    }",
  "    if (eventType != \"1\" && eventType != \"3\") { return; }",
  "    if (parse_object_to_string(sensedIff) == Agent._iffcode()) { return; }",
  "    var sensedLocation = Location(sensedLon, sensedLat, sensedHgt, sensedRef, 0.0);",
  "    if (commandMode == 2.0 && persistentTargetId == sensedId)",
  "    {",
  "        Agent.variables[\"targetlocation\"].set(sensedLocation);",
  "        if (effectiveTargetId == persistentTargetId) { Agent.variables[\"PointTo\"].set(sensedLocation); }",
  "    }",
  "    var sensedAgent = system_other_agent(to_uint64(sensedId));",
  "    if (!system_exists(sensedAgent)) { return; }",
  "    var sensedKeyword = sensedAgent._agentKeyword();",
  "    var isPriorityMissile = sensedKeyword == \"scenario2_blue_mim104d_pac2_gem_plus\" || sensedKeyword == \"scenario2_blue_tc1_sky_sword\";",
  "    if (!isPriorityMissile) { return; }",
  "    if (effectiveTargetId != persistentTargetId && effectiveTargetId != sensedId) { return; }",
  "    Agent.variables[\"targetid\"].set(sensedId);",
  "    Agent.variables[\"PointTo\"].set(sensedLocation);",
  `    Agent.smd_orient(to_uint64(sensedId),"${sensingFieldKey}",${sensingModsig},sensedLocation,-1,E_FMD_WKMD_REFLECTION_);`,
  `    Agent.smd_orient(to_uint64(sensedId),"${suppressionFieldKey}",${suppressionModsig},sensedLocation,-1,E_FMD_WKMD_REFLECTION_);`,
  "    return;",
  "}",
  "if (eventType == \"2\")",
  "{",
  "    if (effectiveTargetId == sensedId)",
  "    {",
  "        var emptyLocation = Location(0.0, 0.0, 0.0, 1, 0.0);",
  "        Agent.variables[\"targetid\"].set(\"0\");",
  "        Agent.variables[\"PointTo\"].set(emptyLocation);",
  "        Agent.variables[\"targetlocation\"].set(emptyLocation);",
  "    }",
  "    return;",
  "}",
  "if (eventType != \"1\" && eventType != \"3\") { return; }",
  "if (parse_object_to_string(sensedIff) == Agent._iffcode()) { return; }",
  "if (effectiveTargetId != \"0\" && effectiveTargetId != \"\" && effectiveTargetId != sensedId) { return; }",
  "var location = Location(sensedLon, sensedLat, sensedHgt, sensedRef, 0.0);",
  "Agent.variables[\"targetid\"].set(sensedId);",
  "Agent.variables[\"PointTo\"].set(location);",
  "Agent.variables[\"targetlocation\"].set(location);"
];
sensingOoda.oodaDesc = "usage=8感知到蓝方防空导弹时临时优先压制；匹配REMOVE后恢复持续目标。只使用事件位置，无距离计算。";

const suppressionOoda = requireOoda(ewAgent, "ooda_234271764669476867");
suppressionOoda.oodaVersion = 3;
suppressionOoda.oodaScript = [
  "var eventType = parse_object_to_string(Agent.event.event_type);",
  "var selfId = parse_object_to_string(Agent.event.self_id);",
  "var targetId = parse_object_to_string(Agent.event.aid);",
  "if (targetId == selfId) { targetId = parse_object_to_string(Agent.event.bid); }",
  "if (targetId == selfId || targetId == \"0\") { return; }",
  "var effectiveTargetId = Agent.variables[\"targetid\"].get();",
  "if (eventType == \"2\")",
  "{",
  "    if (effectiveTargetId == targetId) { Agent.variables[\"suppresCommandStatus\"].set(0.0); }",
  "    return;",
  "}",
  "if (eventType != \"1\" && eventType != \"3\") { return; }",
  "if (effectiveTargetId != targetId) { return; }",
  "Agent.variables[\"suppresCommandStatus\"].set(1.0);",
];
suppressionOoda.scriptTalk = [
  "usage=3事件只维护当前实际目标的覆盖状态，不改写持续目标或导弹优先目标。"
];
suppressionOoda.oodaDesc = "usage=3 ADD/UPDATE/REMOVE是实际覆盖的权威信号；主动压制命令保持独立，不做距离计算。";

const mpq65SuppressionOoda = requireOoda(mpq65Agent, "ooda_mpq65_ew_suppression_20260916");
mpq65SuppressionOoda.oodaVersion = 3;
mpq65SuppressionOoda.oodaScript = [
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
  `    Agent.smd_orient("${radarSearchFieldKey}",${radarSearchModsig},Agent._attitude(),E_FMD_WKMD___SEARCH___);`,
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
  `Agent.smd_orient("${radarSearchFieldKey}",${radarSearchModsig},Agent._attitude(),E_FMD_WKMD____SLEEP___);`
];
mpq65SuppressionOoda.scriptTalk = [
  "usage=3事件兼容自身位于A端或B端；ADD/UPDATE停扫，REMOVE恢复扫描。"
];
mpq65SuppressionOoda.oodaDesc = "电子压制状态仅由usage=3事件驱动；按事件两端识别压制源，不计算距离。";

const modeVardef = (ewAgent.vardefs || []).find(item => item.varKeyword === "activeSuppressionMode");
if (modeVardef) {
  modeVardef.varNameI18n = "压制模式(0自动/2目标/3方位/4导弹临时)";
}

db.Agent.replaceOne({_id: ewAgentId}, ewAgent);
db.Agent.replaceOne({_id: mpq65AgentId}, mpq65Agent);

for (const instance of ewInstances) {
  const instanceModeVardef = (instance.vardefs || []).find(item => item.varKeyword === "activeSuppressionMode");
  if (instanceModeVardef) {
    instanceModeVardef.varNameI18n = "压制模式(0自动/2目标/3方位/4导弹临时)";
  }
  db.AgentInstance.replaceOne({_id: instance._id}, instance);
}
for (const instance of mpq65Instances) {
  for (const vardef of suppressionStateVarDefs) {
    ensureVariable(instance, vardef);
  }
  db.AgentInstance.replaceOne({_id: instance._id}, instance);
}

const saved = requireDocument(db.Agent, ewAgentId);
const savedMpq65 = requireDocument(db.Agent, mpq65AgentId);
const activeAction = (saved.axns || []).find(action => action.axnKeyword === "ActiveSuppression");
const periodicAction = (saved.axns || []).find(action => action.axnKeyword === "exeSuppres");
const savedSensingOoda = requireOoda(saved, "ooda_227437157316227072");
const savedSuppressionOoda = requireOoda(saved, "ooda_234271764669476867");
const savedMpq65SuppressionOoda = requireOoda(savedMpq65, "ooda_mpq65_ew_suppression_20260916");

if (!activeAction || !activeAction.axnActivated || activeAction.vardefs.length !== 5) {
  throw new Error("ActiveSuppression action was not saved correctly");
}
if (activeAction.axnScript.some(line => line.includes("system_other_agent")) ||
    !activeAction.axnScript.some(line => line.includes(suppressionFieldKey)) ||
    !activeAction.axnScript.some(line => line.includes("missileOverrideActive"))) {
  throw new Error("ActiveSuppression target resolution/orientation is incomplete");
}
if (!periodicAction || periodicAction.axnRunningPlan !== 33 ||
    !periodicAction.axnScript.some(line => line.includes("commandMode == 3.0")) ||
    !periodicAction.axnScript.some(line => line.includes("persistentRecycled")) ||
    !periodicAction.axnScript.some(line => line.includes("hitLifecycle")) ||
    !periodicAction.axnScript.some(line => line.includes("Agent.smd_orient(0"))) {
  throw new Error("Periodic suppression tracking was not saved correctly");
}
if (!savedSensingOoda.oodaScript.some(line => line.includes("isPriorityMissile")) ||
    !savedSensingOoda.oodaScript.some(line => line.includes("restoreLocation")) ||
    !savedSensingOoda.oodaScript.some(line => line.includes("commandMode == 4.0")) ||
    savedSuppressionOoda.oodaScript.some(line => line.includes("activeSuppressionTargetId\"].set")) ||
    savedSuppressionOoda.oodaScript.some(line => line.includes("distance"))) {
  throw new Error("OODA active-command isolation was not saved correctly");
}
if (savedMpq65SuppressionOoda.oodaVersion !== 3 ||
    !savedMpq65SuppressionOoda.oodaScript.some(line => line.includes("suppressorId == selfId")) ||
    !savedMpq65SuppressionOoda.oodaScript.some(line => line.includes("radarScanState") && line.includes("sleep")) ||
    !savedMpq65SuppressionOoda.oodaScript.some(line => line.includes("suppressionSourceAgentId") && line.includes("suppressorId")) ||
    savedMpq65SuppressionOoda.oodaScript.some(line => line.includes("distance"))) {
  throw new Error("MPQ-65 suppression event endpoint handling was not saved correctly");
}

printjson({
  ok: 1,
  ewAgentId,
  ewInstanceIds: ewInstances.map(instance => instance._id),
  activeAction: activeAction.axnKeyword,
  targetTrackingPeriodMs: periodicAction.axnRunningPlan,
  sensingOodaVersion: savedSensingOoda.oodaVersion,
  suppressionOodaVersion: savedSuppressionOoda.oodaVersion,
  mpq65SuppressionOodaVersion: savedMpq65SuppressionOoda.oodaVersion
});
MONGO_JS
