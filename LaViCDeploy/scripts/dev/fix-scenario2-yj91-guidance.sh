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
const yj91AgentId = "AGENTKEY_234267187431170048";
const guidanceOodaId = "ooda_yj91_antiradiation_guidance_20260916";
const obsoleteSelectedTargetHitOodaId = "ooda_yj91_selected_target_hit_20260916";
const reflectionOodaId = "ooda_227515854932631558";
const genericHitOodaId = "ooda_234300000000000009";
const hitFieldKey = "field_232509962114756608";
const sensingFieldKey = "field_226805030764863491";
const sensingRadius = 50000;
const sensingAzimuthWidth = 60;
const sensingPitchWidth = 60;
// Give the physical proximity field enough margin to intersect the selected
// target model. The target-id guard below prevents pass-through hits.
const hitRadius = 350;
const hitLifecycleVar = "hitLifecycle";
const hitSourceAgentIdVar = "hitSourceAgentId";
const targetIdVarDef = {
  varKeyword: "targetid",
  varName: "targetid",
  varSig: "targetid",
  varNameI18n: "Selected target instance id",
  i18nLabels: [],
  varType: "String",
  stdCode: "",
  varSchema: {},
  varDefault: [""],
  access: 0,
  varDecorator: "",
  varDecoratorSettings: {},
  varIndexCode: 0
};
const hitLifecycleVarDef = {
  varKeyword: hitLifecycleVar,
  varName: hitLifecycleVar,
  varSig: hitLifecycleVar,
  varNameI18n: "Hit lifecycle state",
  i18nLabels: [],
  varType: "String",
  stdCode: "",
  varSchema: {},
  varDefault: ["active"],
  access: 0,
  varDecorator: "",
  varDecoratorSettings: {},
  varIndexCode: 0
};
const hitSourceAgentIdVarDef = {
  varKeyword: hitSourceAgentIdVar,
  varName: hitSourceAgentIdVar,
  varSig: hitSourceAgentIdVar,
  varNameI18n: "Physical hit source instance id",
  i18nLabels: [],
  varType: "String",
  stdCode: "",
  varSchema: {},
  varDefault: ["0"],
  access: 0,
  varDecorator: "",
  varDecoratorSettings: {},
  varIndexCode: 0
};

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

function upsertOoda(agent, definition) {
  agent.oodas = agent.oodas || [];
  const index = agent.oodas.findIndex(ooda => ooda.scriptId === definition.scriptId);
  if (index >= 0) {
    agent.oodas[index] = definition;
  } else {
    agent.oodas.push(definition);
  }
}

const yj91 = requireDocument(db.Agent, yj91AgentId);

db.LavicConfigBackups.updateOne(
  {_id: "scenario2-yj91-guidance-before-20260916"},
  {$setOnInsert: {
    createdAt: new Date(),
    agent: deepCopy(yj91)
  }},
  {upsert: true}
);

const hitField = (yj91.fldmds || []).find(field => field.fldmdkey === hitFieldKey);
const hitMedia = (hitField?.smds || []).find(smd => smd.frqusage === 9);
if (!hitMedia) {
  throw new Error(`Missing YJ-91 usage=9 media in ${hitFieldKey}`);
}
hitField.fldmdName = "爆炸/近炸域";
hitField.fldmdNameI18n = "Explosion / proximity-fuze field";
hitMedia.radius = hitRadius;

const sensingField = (yj91.fldmds || []).find(field => field.fldmdkey === sensingFieldKey);
const sensingMedia = (sensingField?.smds || []).find(smd => smd.frqusage === 8);
if (!sensingMedia) {
  throw new Error(`Missing YJ-91 usage=8 media in ${sensingFieldKey}`);
}
// Model the onboard terminal seeker as a fixed forward sector. Its radius is
// not the current target distance and must not contract during approach.
sensingField.fldmdName = "末制导感知域";
sensingField.fldmdNameI18n = "Terminal guidance sensing field";
sensingMedia.radius = sensingRadius;
sensingMedia.dazm = sensingAzimuthWidth;
sensingMedia.dpch = sensingPitchWidth;

// Keep the selected runtime instance id on the missile as launch metadata and
// for follow-on guidance/target-selection extensions.
yj91.vardefs = yj91.vardefs || [];
if (!yj91.vardefs.some(variable => variable.varKeyword === "targetid")) {
  yj91.vardefs.push(deepCopy(targetIdVarDef));
}

// The legacy reflection OODA receives every usage=8 event delivered to this
// agent. Restrict it to events where YJ-91 is the sensed B-side entity so its
// REMOVE branch cannot recycle the missile's own detection media.
const reflectionOoda = (yj91.oodas || []).find(ooda => ooda.scriptId === reflectionOodaId);
if (!reflectionOoda) {
  throw new Error(`Missing YJ-91 reflection OODA ${reflectionOodaId}`);
}
const reflectionTargetGuard = "if(Agent.event.bid != Agent.event.self_id) { return; }";
if (!(reflectionOoda.oodaScript || []).includes(reflectionTargetGuard)) {
  const fieldCommentIndex = reflectionOoda.oodaScript.findIndex(line =>
    String(line).includes("指定回波感知域")
  );
  if (fieldCommentIndex < 0) {
    throw new Error("Cannot locate insertion point in YJ-91 reflection OODA");
  }
  reflectionOoda.oodaScript.splice(fieldCommentIndex, 0, reflectionTargetGuard);
}
const reflectionFriendlyIffGuard = "if(Agent.event.a_iffcode == Agent.event.self_iffcode) { return; }";
if (!(reflectionOoda.oodaScript || []).includes(reflectionFriendlyIffGuard)) {
  const targetGuardIndex = reflectionOoda.oodaScript.indexOf(reflectionTargetGuard);
  if (targetGuardIndex < 0) {
    throw new Error("Cannot locate target guard in YJ-91 reflection OODA");
  }
  reflectionOoda.oodaScript.splice(targetGuardIndex + 1, 0, reflectionFriendlyIffGuard);
}
reflectionOoda.oodaVersion = 2;
reflectionOoda.oodaScript = (reflectionOoda.oodaScript || []).map(line =>
  String(line).includes("Agent.smd_set_status(Agent.event.modsig")
    ? "        return;"
    : String(line).replace(
        "Agent.event.abdist, E_FMD_WKMD_REFLECTION_",
        "-1, E_FMD_WKMD_REFLECTION_"
      )
);
reflectionOoda.oodaVersion = 5;

const retargetAction = (yj91.axns || []).find(action => action.axnKeyword === "fU2uAdMN");
if (!retargetAction) {
  throw new Error("Missing YJ-91 target-change action fU2uAdMN");
}
retargetAction.axnVersion = 2;
retargetAction.axnScript = [
  "var num = Numbers();",
  "num.push_back(Location.lon);",
  "num.push_back(Location.lat);",
  "num.push_back(Location.hgt);",
  "Agent.dyn_set_mode(\"MissionDynamicsDefault\", 30, num);"
];
retargetAction.scriptTalk = [
  "更新当前制导点，不重新发射导弹。"
];
retargetAction.axnDesc = "将外部提供的位置交给导弹动力插件的动态目标更新模式。";

const launchAction = (yj91.axns || []).find(action => action.axnKeyword === "wTWpSCUl");
if (!launchAction) {
  throw new Error("Missing YJ-91 launch action wTWpSCUl");
}
launchAction.vardefs = launchAction.vardefs || [];
if (!launchAction.vardefs.some(variable => variable.varKeyword === "targetId")) {
  launchAction.vardefs.push({
    varKeyword: "targetId",
    varName: "targetId",
    varSig: "targetId",
    varNameI18n: "Target instance id",
    i18nLabels: [],
    varType: "String",
    stdCode: "",
    varSchema: {},
    varDefault: [""],
    access: 1,
    varDecorator: "",
    varDecoratorSettings: {},
    varIndexCode: 0
  });
}
launchAction.axnVersion = 2;
launchAction.axnScript = [
  "if (!Agent._set_string_variable(\"targetid\", targetId)) { return; }",
  "Agent._set_speed(420.0);",
  "Agent._detach(\"MissionDynamicsDefault\", \"\", Location);",
  "var num = Numbers();",
  "num.push_back(Location.lon);",
  "num.push_back(Location.lat);",
  "num.push_back(Location.hgt);",
  "Agent.dyn_set_mode(\"MissionDynamicsDefault\", 0, num);"
];

upsertOoda(yj91, {
  scriptId: guidanceOodaId,
  oodaName: "反辐射感知制导",
  oodaNameI18n: "Anti-radiation sensing guidance",
  scriptLang: 0,
  oodaVersion: 1,
  oodaActivated: true,
  oodaUsageFilter: 8,
  oodaScript: [
    "var eventType = parse_object_to_string(Agent.event.event_type);",
    "if (eventType != \"1\" && eventType != \"3\") { return; }",
    "if (parse_object_to_string(Agent.event.aid) != parse_object_to_string(Agent.event.self_id)) { return; }",
    "if (parse_object_to_string(Agent.event.bid) == parse_object_to_string(Agent.event.self_id)) { return; }",
    "if (parse_object_to_string(Agent.event.b_iffcode) == Agent._iffcode()) { return; }",
    "var selectedTargetId = Agent.variables[\"targetid\"].get();",
    "if (selectedTargetId == \"\") { return; }",
    "if (parse_object_to_string(Agent.event.bid) != selectedTargetId) { return; }",
    "var num = Numbers();",
    "num.push_back(Agent.event.blon);",
    "num.push_back(Agent.event.blat);",
    "num.push_back(Agent.event.bhgt);",
    "Agent.dyn_set_mode(\"MissionDynamicsDefault\", 30, num);"
  ],
  scriptTalk: [
    "自身usage=8感知域收到所选目标实例的ADD/UPDATE后，直接用B端位置更新制导点。",
    "REMOVE不清空制导点，导弹继续飞向最后一个有效位置。"
  ],
  oodaDesc: "目标更新仅匹配发射时保存的targetid，并使用感知事件位置；命中、销毁由usage=9 OODA闭环处理。"
});

yj91.oodas = (yj91.oodas || [])
  .filter(ooda => ooda.scriptId !== obsoleteSelectedTargetHitOodaId);

db.Agent.replaceOne({_id: yj91AgentId}, yj91);

// Existing scenario instances carry their own variable definitions and pools.
// Keep them in sync with the template so the launch action can persist the
// selected runtime target id.
const yj91Instances = db.AgentInstance.find({agentKey: yj91AgentId}).toArray();
db.LavicConfigBackups.updateOne(
  {_id: "scenario2-yj91-instance-targetid-before-20260916"},
  {$setOnInsert: {
    createdAt: new Date(),
    instances: yj91Instances.map(deepCopy)
  }},
  {upsert: true}
);
for (const instance of yj91Instances) {
  instance.vardefs = instance.vardefs || [];
  if (!instance.vardefs.some(variable => variable.varKeyword === "targetid")) {
    instance.vardefs.push(deepCopy(targetIdVarDef));
  }
  instance.varpool = instance.varpool || [];
  if (!instance.varpool.some(variable => variable.varSig === "targetid")) {
    instance.varpool.push({varSig: "targetid", varData: [""]});
  }
  db.AgentInstance.replaceOne({_id: instance._id}, instance);
}

const hitTargets = db.Agent.find({"oodas.scriptId": genericHitOodaId}).toArray();
if (hitTargets.length === 0) {
  throw new Error(`Missing generic hit OODA ${genericHitOodaId}`);
}
db.LavicConfigBackups.updateOne(
  {_id: "scenario2-hit-target-filter-before-20260916"},
  {$setOnInsert: {
    createdAt: new Date(),
    agents: hitTargets.map(deepCopy)
  }},
  {upsert: true}
);

for (const target of hitTargets) {
  const hitOoda = (target.oodas || []).find(ooda => ooda.scriptId === genericHitOodaId);
  target.vardefs = target.vardefs || [];
  if (!target.vardefs.some(variable => variable.varKeyword === hitLifecycleVar)) {
    target.vardefs.push(deepCopy(hitLifecycleVarDef));
  }
  if (!target.vardefs.some(variable => variable.varKeyword === hitSourceAgentIdVar)) {
    target.vardefs.push(deepCopy(hitSourceAgentIdVarDef));
  }
  hitOoda.oodaVersion = 8;
  hitOoda.oodaScript = [
    "// usage=9 ADD/UPDATE is the physical hit trigger; no scripted range calculation.",
    "if (Agent.event.event_type == E_EVENT_MODE_ADD || Agent.event.event_type == E_EVENT_MODE_UPDATE)",
    "{",
    "    if (Agent.event.aid == Agent.event.self_id) { return; }",
    "    if (Agent.event.a_iffcode == Agent.event.self_iffcode) { return; }",
    "    var weapon = system_other_agent(Agent.event.aid);",
    "    if (weapon._id() == 0) { return; }",
    "    if (weapon._agentKeyword() == \"scenario2_red_yj91\")",
    "    {",
    "        var selectedTargetId = weapon._get_string_variable(\"targetid\");",
    "        if (selectedTargetId == \"\") { return; }",
    "        if (selectedTargetId != parse_object_to_string(Agent.event.self_id)) { return; }",
    "    }",
    "    Agent._destroy_by_physical_hit(Agent.event.aid);",
    "    weapon._destroy_by_physical_hit(Agent.event.self_id);",
    "}"
  ];
  hitOoda.scriptTalk = [
    "usage=9事件负责命中；YJ-91仅命中发射时targetid指定的实例，沿途其他实体忽略。"
  ];
  hitOoda.oodaDesc = "usage=9 ADD/UPDATE命中；不计算距离；YJ-91按实例targetid过滤穿越事件，其他武器保持通用命中。";
  db.Agent.replaceOne({_id: target._id}, target);
}

// Runtime instances own their variable pools.  Mirror the lifecycle marker so
// other OODA/actions can distinguish a recycled pooled handle from a live
// instance without adding timeout or distance heuristics.
const hitTargetAgentIds = hitTargets.map(target => target._id);
const hitTargetInstances = db.AgentInstance.find({agentKey: {$in: hitTargetAgentIds}}).toArray();
for (const instance of hitTargetInstances) {
  instance.vardefs = instance.vardefs || [];
  if (!instance.vardefs.some(variable => variable.varKeyword === hitLifecycleVar)) {
    instance.vardefs.push(deepCopy(hitLifecycleVarDef));
  }
  if (!instance.vardefs.some(variable => variable.varKeyword === hitSourceAgentIdVar)) {
    instance.vardefs.push(deepCopy(hitSourceAgentIdVarDef));
  }
  instance.varpool = instance.varpool || [];
  const lifecycleValue = instance.varpool.find(variable => variable.varSig === hitLifecycleVar);
  if (lifecycleValue) {
    lifecycleValue.varData = ["active"];
  } else {
    instance.varpool.push({varSig: hitLifecycleVar, varData: ["active"]});
  }
  const hitSourceValue = instance.varpool.find(variable => variable.varSig === hitSourceAgentIdVar);
  if (hitSourceValue) {
    hitSourceValue.varData = ["0"];
  } else {
    instance.varpool.push({varSig: hitSourceAgentIdVar, varData: ["0"]});
  }
  db.AgentInstance.replaceOne({_id: instance._id}, instance);
}

const updated = requireDocument(db.Agent, yj91AgentId);
const updatedOoda = (updated.oodas || []).find(ooda => ooda.scriptId === guidanceOodaId);
const updatedReflectionOoda = (updated.oodas || []).find(ooda => ooda.scriptId === reflectionOodaId);
const updatedAction = (updated.axns || []).find(action => action.axnKeyword === "fU2uAdMN");
const updatedLaunchAction = (updated.axns || []).find(action => action.axnKeyword === "wTWpSCUl");
const updatedHitMedia = (updated.fldmds || [])
  .flatMap(field => field.smds || [])
  .find(smd => smd.frqusage === 9);
const updatedSensingMedia = (updated.fldmds || [])
  .flatMap(field => field.smds || [])
  .find(smd => smd.frqusage === 8);
const validation = {
  agent: updated._id,
  targetChangeUsesMode30: (updatedAction?.axnScript || []).some(line =>
    line.includes("MissionDynamicsDefault") && line.includes(", 30,")
  ),
  launchStoresTargetId: Boolean(updatedLaunchAction &&
    (updatedLaunchAction.vardefs || []).some(variable => variable.varKeyword === "targetId") &&
    (updatedLaunchAction.axnScript || []).some(line =>
      line.includes('_set_string_variable("targetid"')
    )),
  guidanceOoda: {
    active: updatedOoda?.oodaActivated,
    usage: updatedOoda?.oodaUsageFilter,
    version: updatedOoda?.oodaVersion,
    usesOwnSensor: (updatedOoda?.oodaScript || []).some(line => line.includes("event.aid")),
    usesSensedLocation: (updatedOoda?.oodaScript || []).some(line => line.includes("event.blon")),
    usesSelectedTargetId: (updatedOoda?.oodaScript || []).some(line =>
      line.includes('variables["targetid"]')
    ),
    hasHardcodedTargetType: (updatedOoda?.oodaScript || []).some(line =>
      line.includes("scenario2_blue_an_mpq_65_radar")
    )
  },
  obsoleteMissileHitOodaRemoved: !(updated.oodas || [])
    .some(ooda => ooda.scriptId === obsoleteSelectedTargetHitOodaId),
  reflectionTargetGuard: Boolean(updatedReflectionOoda &&
    (updatedReflectionOoda.oodaScript || []).includes(reflectionTargetGuard)),
  reflectionFriendlyIffGuard: Boolean(updatedReflectionOoda &&
    (updatedReflectionOoda.oodaScript || []).includes(reflectionFriendlyIffGuard)),
  reflectionRemoveDoesNotRecycle: Boolean(updatedReflectionOoda &&
    !(updatedReflectionOoda.oodaScript || []).some(line =>
      String(line).includes("Agent.smd_set_status(Agent.event.modsig")
    )),
  reflectionKeepsFixedRadius: Boolean(updatedReflectionOoda &&
    (updatedReflectionOoda.oodaScript || []).some(line =>
      String(line).includes("-1, E_FMD_WKMD_REFLECTION_")
    ) &&
    !(updatedReflectionOoda.oodaScript || []).some(line =>
      String(line).includes("Agent.event.abdist, E_FMD_WKMD_REFLECTION_")
    )),
  sensingDomain: updatedSensingMedia ? {
    radius: updatedSensingMedia.radius,
    dazm: updatedSensingMedia.dazm,
    dpch: updatedSensingMedia.dpch
  } : null,
  hitRadius: updatedHitMedia ? updatedHitMedia.radius : null,
  targetIdReadyInstances: db.AgentInstance.countDocuments({
    agentKey: yj91AgentId,
    vardefs: {$elemMatch: {varKeyword: "targetid", varType: "String"}},
    varpool: {$elemMatch: {varSig: "targetid"}}
  }),
  yj91InstanceCount: yj91Instances.length,
  targetIdGuardedHitOodas: db.Agent.countDocuments({
    "oodas": {$elemMatch: {
      scriptId: genericHitOodaId,
      oodaVersion: 8,
      oodaScript: {$elemMatch: {$regex: /_get_string_variable\(.*targetid/}}
    }}
  }),
  lifecycleMarkedHitOodas: db.Agent.countDocuments({
    "oodas": {$elemMatch: {
      scriptId: genericHitOodaId,
      oodaVersion: 8,
      oodaScript: {$elemMatch: {$regex: /_destroy_by_physical_hit/}}
    }}
  }),
  lifecycleReadyInstances: db.AgentInstance.countDocuments({
    agentKey: {$in: hitTargetAgentIds},
    vardefs: {$elemMatch: {varKeyword: hitLifecycleVar, varType: "String"}},
    varpool: {$elemMatch: {varSig: hitLifecycleVar, varData: ["active"]}}
  }),
  hitSourceReadyInstances: db.AgentInstance.countDocuments({
    agentKey: {$in: hitTargetAgentIds},
    vardefs: {$elemMatch: {varKeyword: hitSourceAgentIdVar, varType: "String"}},
    varpool: {$elemMatch: {varSig: hitSourceAgentIdVar, varData: ["0"]}}
  }),
  hitTargetInstanceCount: hitTargetInstances.length
};

if (!validation.targetChangeUsesMode30 ||
    !validation.launchStoresTargetId ||
    !validation.guidanceOoda.active ||
    validation.guidanceOoda.usage !== 8 ||
    !validation.guidanceOoda.usesOwnSensor ||
    !validation.guidanceOoda.usesSensedLocation ||
    !validation.guidanceOoda.usesSelectedTargetId ||
    validation.guidanceOoda.hasHardcodedTargetType ||
    !validation.obsoleteMissileHitOodaRemoved ||
    !validation.reflectionTargetGuard ||
    !validation.reflectionFriendlyIffGuard ||
    !validation.reflectionRemoveDoesNotRecycle ||
    !validation.reflectionKeepsFixedRadius ||
    validation.sensingDomain?.radius !== sensingRadius ||
    validation.sensingDomain?.dazm !== sensingAzimuthWidth ||
    validation.sensingDomain?.dpch !== sensingPitchWidth ||
    validation.hitRadius !== hitRadius ||
    validation.targetIdReadyInstances !== validation.yj91InstanceCount ||
    validation.targetIdGuardedHitOodas !== hitTargets.length ||
    validation.lifecycleMarkedHitOodas !== hitTargets.length ||
    validation.lifecycleReadyInstances !== validation.hitTargetInstanceCount ||
    validation.hitSourceReadyInstances !== validation.hitTargetInstanceCount) {
  throw new Error(`YJ-91 guidance validation failed: ${EJSON.stringify(validation)}`);
}

print(EJSON.stringify(validation, null, 2));
MONGO_JS
