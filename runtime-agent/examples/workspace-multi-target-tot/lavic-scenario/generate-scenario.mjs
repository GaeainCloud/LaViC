import fs from "node:fs";
import path from "node:path";
import { fileURLToPath } from "node:url";

const here = path.dirname(fileURLToPath(import.meta.url));
const repoRoot = path.resolve(here, "../../../..");
const sourcePath = path.join(
  repoRoot,
  "runtime-agent/examples/workspace-forest-fire/lavic-scenario/forest-fire-lavic-scenario.json",
);
const vehicleTemplatePath = path.join(
  repoRoot,
  "GaeactorEngineDynaModex/Agents/VehicleSimple/VehicleSimple.json",
);
const loiterTemplatePath = path.join(
  repoRoot,
  "GaeactorEngineDynaModex/Agents/LoiterMunition/LoiterMunition.json",
);
const outputPath = path.join(here, "multi-target-tot-lavic-scenario.json");
const manifestPath = path.join(here, "validation/expected-manifest.json");

const CAMP_BLUE = "camp_227416402158235648";
const CAMP_RED = "camp_227416399215669248";
const CAMP_NPC = "NPC";
const SENSING_RANGE_SCALE = 1 / 3;

const clone = (value) => structuredClone(value);
const slug = (value) => value.replaceAll("-", "_");

const source = JSON.parse(fs.readFileSync(sourcePath, "utf8"))[0];
const vehicleDynamics = JSON.parse(fs.readFileSync(vehicleTemplatePath, "utf8"));
const loiterDynamics = JSON.parse(fs.readFileSync(loiterTemplatePath, "utf8"));

const aircraftBase = source.agents.find((agent) => agent.entitySignature === "airtanker-01");
const uavBase = source.agents.find((agent) => agent.entitySignature === "uav-observer-01");
const weaponBase = source.agents.find((agent) => agent.entitySignature === "fire-bomb-01");
const targetBase = source.agents.find((agent) => agent.entitySignature === "fire-source-001");
const supportBase = source.agents.find((agent) => agent.entitySignature === "forest-airport-001");

if (!aircraftBase || !uavBase || !weaponBase || !targetBase || !supportBase) {
  throw new Error("The forest-fire source scenario is missing a required reusable template.");
}

const aircraftRoutes = {
  bomber: [
    [121.52, 29.82, 8000, 210],
    [121.72, 29.78, 8500, 220],
    [121.9, 29.72, 8500, 220],
    [121.7, 29.85, 8500, 220],
    [121.52, 29.82, 4000, 190],
  ],
  strike: [
    [121.55, 29.38, 1000, 190],
    [121.76, 29.4, 1500, 220],
    [121.93, 29.45, 1200, 230],
    [122.07, 29.5, 900, 220],
    [121.85, 29.36, 2500, 240],
    [121.55, 29.38, 1000, 180],
  ],
  tanker: [
    [121.48, 29.66, 6500, 180],
    [121.68, 29.7, 6500, 180],
    [121.68, 29.62, 6500, 180],
    [121.48, 29.58, 6500, 180],
  ],
  uavNorth: [
    [121.95, 29.58, 3200, 60],
    [122.0, 29.64, 3200, 60],
    [122.1, 29.64, 3200, 60],
    [122.15, 29.58, 3200, 60],
    [122.1, 29.52, 3200, 60],
    [122.0, 29.52, 3200, 60],
    [121.95, 29.58, 3200, 60],
    [122.0, 29.55, 3200, 60],
    [122.1, 29.55, 3200, 60],
    [122.15, 29.58, 3200, 60],
    [122.1, 29.61, 3200, 60],
    [122.0, 29.61, 3200, 60],
  ],
  uavSouth: [
    [122.06, 29.5, 3000, 60],
    [122.11, 29.56, 3000, 60],
    [122.21, 29.56, 3000, 60],
    [122.26, 29.5, 3000, 60],
    [122.21, 29.44, 3000, 60],
    [122.11, 29.44, 3000, 60],
    [122.06, 29.5, 3000, 60],
    [122.11, 29.47, 3000, 60],
    [122.21, 29.47, 3000, 60],
    [122.26, 29.5, 3000, 60],
    [122.21, 29.53, 3000, 60],
    [122.11, 29.53, 3000, 60],
  ],
};

const targets = [
  { id: "red-radar-a1", name: "红方 A 区警戒雷达 1", type: "radar", location: [121.98, 29.62, 40], requiredHits: 1, radius: 150, state: "disabled", weapons: ["blue-cm-01", "blue-pgm-05"], window: [580, 620], objective: 1 },
  { id: "red-radar-a2", name: "红方 A 区警戒雷达 2", type: "radar", location: [122.02, 29.59, 35], requiredHits: 1, radius: 150, state: "disabled", weapons: ["blue-cm-02", "blue-pgm-06"], window: [580, 620], objective: 1 },
  { id: "red-runway-b1", name: "红方 B 区跑道节点 1", type: "runway", location: [122.1, 29.52, 10], requiredHits: 2, radius: 180, state: "disabled", weapons: ["blue-cm-03", "blue-cm-04", "blue-pgm-03"], window: [640, 680], objective: 1 },
  { id: "red-runway-b2", name: "红方 B 区跑道节点 2", type: "runway", location: [122.115, 29.535, 10], requiredHits: 2, radius: 180, state: "disabled", weapons: ["blue-cm-05", "blue-cm-06", "blue-pgm-04"], window: [640, 680], objective: 1 },
  { id: "red-fuel-b1", name: "红方 B 区油料库 1", type: "fuel_depot", location: [122.08, 29.55, 15], requiredHits: 1, radius: 150, state: "destroyed", weapons: ["blue-pgm-01"], window: [650, 700], objective: 1 },
  { id: "red-fuel-b2", name: "红方 B 区油料库 2", type: "fuel_depot", location: [122.13, 29.56, 15], requiredHits: 1, radius: 150, state: "destroyed", weapons: ["blue-pgm-02"], window: [650, 700], objective: 1 },
  { id: "red-c2-c1", name: "红方 C 区指挥节点", type: "command_post", location: [122.22, 29.48, 30], requiredHits: 2, radius: 120, state: "destroyed", weapons: ["blue-cm-07", "blue-cm-08", "blue-pgm-07", "blue-pgm-08"], window: [700, 740], objective: 1 },
  { id: "red-tel-c1", name: "红方 C 区机动发射车 1", type: "mobile_tel", location: [122.19, 29.45, 20], requiredHits: 1, radius: 120, state: "destroyed", weapons: ["blue-loiter-01"], window: [600, 900], objective: 1, mobile: true, route: [[122.19, 29.45, 20, 12], [122.205, 29.44, 20, 12], [122.215, 29.455, 20, 10], [122.198, 29.465, 20, 10], [122.19, 29.45, 20, 12]] },
  { id: "red-tel-c2", name: "红方 C 区机动发射车 2", type: "mobile_tel", location: [122.25, 29.455, 20], requiredHits: 1, radius: 120, state: "destroyed", weapons: ["blue-loiter-02"], window: [600, 900], objective: 1, mobile: true, route: [[122.25, 29.455, 20, 12], [122.265, 29.445, 20, 12], [122.275, 29.46, 20, 10], [122.258, 29.47, 20, 10], [122.25, 29.455, 20, 12]] },
  { id: "red-decoy-c1", name: "红方 C 区诱饵 1", type: "decoy", location: [122.205, 29.465, 20], requiredHits: 1, radius: 120, state: "decoy_hit", weapons: ["blue-pgm-07", "blue-loiter-01"], window: [600, 900], objective: 0 },
  { id: "red-decoy-c2", name: "红方 C 区诱饵 2", type: "decoy", location: [122.265, 29.47, 20], requiredHits: 1, radius: 120, state: "decoy_hit", weapons: ["blue-pgm-08", "blue-loiter-02"], window: [600, 900], objective: 0 },
];

const targetById = new Map(targets.map((target) => [target.id, target]));

const platforms = [
  { id: "blue-airbase-01", name: "蓝方联合打击基地", type: "airbase", route: [[121.52, 29.58, 0, 0]], camp: CAMP_NPC },
  { id: "blue-bomber-01", name: "蓝方轰炸机 1", type: "bomber", route: aircraftRoutes.bomber, payloads: ["blue-cm-01", "blue-cm-02", "blue-cm-03", "blue-cm-04"] },
  { id: "blue-bomber-02", name: "蓝方轰炸机 2", type: "bomber", route: aircraftRoutes.bomber.map(([lon, lat, alt, speed]) => [lon, lat - 0.015, alt + 200, speed]), payloads: ["blue-cm-05", "blue-cm-06", "blue-cm-07", "blue-cm-08"] },
  { id: "blue-strike-01", name: "蓝方攻击机 1", type: "strike_aircraft", route: aircraftRoutes.strike, payloads: ["blue-pgm-01", "blue-pgm-02"] },
  { id: "blue-strike-02", name: "蓝方攻击机 2", type: "strike_aircraft", route: aircraftRoutes.strike.map(([lon, lat, alt, speed]) => [lon, lat - 0.01, alt + 100, speed]), payloads: ["blue-pgm-03", "blue-pgm-04"] },
  { id: "blue-strike-03", name: "蓝方攻击机 3", type: "strike_aircraft", route: aircraftRoutes.strike.map(([lon, lat, alt, speed]) => [lon, lat - 0.02, alt + 200, speed]), payloads: ["blue-pgm-05", "blue-pgm-06", "blue-loiter-01"] },
  { id: "blue-strike-04", name: "蓝方攻击机 4", type: "strike_aircraft", route: aircraftRoutes.strike.map(([lon, lat, alt, speed]) => [lon, lat - 0.03, alt + 300, speed]), payloads: ["blue-pgm-07", "blue-pgm-08", "blue-loiter-02"] },
  { id: "blue-isr-uav-01", name: "蓝方 ISR 无人机 1", type: "isr_uav", route: aircraftRoutes.uavNorth },
  { id: "blue-isr-uav-02", name: "蓝方 ISR 无人机 2", type: "isr_uav", route: aircraftRoutes.uavSouth },
  { id: "blue-tanker-01", name: "蓝方空中加油机", type: "tanker", route: aircraftRoutes.tanker },
];
const autoStartUavs = new Set(platforms.filter((item) => item.type === "isr_uav").map((item) => item.id));
const runtimeControlledMovers = new Set([
  ...platforms.filter((item) => item.type !== "airbase" && item.type !== "isr_uav").map((item) => item.id),
  ...targets.filter((item) => item.mobile).map((item) => item.id),
]);

const weapons = [
  { id: "blue-cm-01", carrier: "blue-bomber-01", type: "cruise_missile", target: "red-radar-a1" },
  { id: "blue-cm-02", carrier: "blue-bomber-01", type: "cruise_missile", target: "red-radar-a2" },
  { id: "blue-cm-03", carrier: "blue-bomber-01", type: "cruise_missile", target: "red-runway-b1" },
  { id: "blue-cm-04", carrier: "blue-bomber-01", type: "cruise_missile", target: "red-runway-b1" },
  { id: "blue-cm-05", carrier: "blue-bomber-02", type: "cruise_missile", target: "red-runway-b2" },
  { id: "blue-cm-06", carrier: "blue-bomber-02", type: "cruise_missile", target: "red-runway-b2" },
  { id: "blue-cm-07", carrier: "blue-bomber-02", type: "cruise_missile", target: "red-c2-c1" },
  { id: "blue-cm-08", carrier: "blue-bomber-02", type: "cruise_missile", target: "red-c2-c1" },
  { id: "blue-pgm-01", carrier: "blue-strike-01", type: "precision_guided_munition", target: "red-fuel-b1" },
  { id: "blue-pgm-02", carrier: "blue-strike-01", type: "precision_guided_munition", target: "red-fuel-b2" },
  { id: "blue-pgm-03", carrier: "blue-strike-02", type: "precision_guided_munition", target: "red-runway-b1" },
  { id: "blue-pgm-04", carrier: "blue-strike-02", type: "precision_guided_munition", target: "red-runway-b2" },
  { id: "blue-pgm-05", carrier: "blue-strike-03", type: "precision_guided_munition", target: "red-radar-a1" },
  { id: "blue-pgm-06", carrier: "blue-strike-03", type: "precision_guided_munition", target: "red-radar-a2" },
  { id: "blue-pgm-07", carrier: "blue-strike-04", type: "precision_guided_munition", target: "red-c2-c1" },
  { id: "blue-pgm-08", carrier: "blue-strike-04", type: "precision_guided_munition", target: "red-c2-c1" },
  { id: "blue-loiter-01", carrier: "blue-strike-03", type: "loiter_munition", target: "red-tel-c1", loiter: true },
  { id: "blue-loiter-02", carrier: "blue-strike-04", type: "loiter_munition", target: "red-tel-c2", loiter: true },
];

function varDef(id, keyword, type, value, displayName = keyword) {
  const values = Array.isArray(value) ? value : [value];
  return {
    varKeyword: keyword,
    varName: displayName,
    varSig: `Var_${slug(id)}_${keyword}`,
    varNameI18n: displayName,
    i18nLabels: [],
    varType: type,
    stdCode: "",
    varSchema: {},
    varDefault: values.map(String),
    access: 1,
    varDecorator: "",
    varDecoratorSettings: {},
    varIndexCode: 0,
    varUnit: "",
  };
}

function setVariables(agent, id, entries) {
  agent.vardefs = entries.map(({ keyword, type = "String", value, name }) =>
    varDef(id, keyword, type, value, name),
  );
  agent.varpool = agent.vardefs.map((definition) => ({
    varSig: definition.varSig,
    varData: clone(definition.varDefault),
  }));
}

function setVariableValue(agent, keyword, type, value) {
  const values = (Array.isArray(value) ? value : [value]).map(String);
  let definition = agent.vardefs.find((item) => item.varKeyword === keyword);
  if (!definition) {
    definition = varDef(agent.entitySignature, keyword, type, values);
    agent.vardefs.push(definition);
    agent.varpool.push({ varSig: definition.varSig, varData: [...values] });
    return;
  }
  definition.varType = type;
  definition.varDefault = values;
  const pool = agent.varpool.find((item) => item.varSig === definition.varSig);
  if (pool) pool.varData = [...values];
}

function waypointSet(id, points, usage = "mission_route") {
  return {
    wpsKey: `wps_${slug(id)}`,
    wpsUsage: usage,
    wpsKeyword: `${slug(id)}_route`,
    wpsFrame: 0,
    wps: points.map(([lon, lat, alt, speed = 0]) => ({
      wpsCore: [lon, lat, alt, 1, 0],
      useExt: 0,
      speed,
      roll: 0,
      pitch: 0,
      yaw: 0,
      yawEx: 0,
    })),
    wpsGenPOIs: [],
    wpsPathPlanner: "",
    wpsGenFences: [],
    wpsGenTimeConsumed: 0,
    wpsTalk: [`S02 route for ${id}`],
  };
}

function updateFieldIds(agent, index, label, radius, passive = true) {
  if (!agent.fldmds?.length) return;
  const base = 260200000000000000n + BigInt(index * 100);
  agent.fldmds.forEach((field, fieldIndex) => {
    const fieldId = (base + BigInt(fieldIndex * 10 + 1)).toString();
    field.fldmdName = label;
    field.fldmdNameI18n = label;
    field.fldmdkwd = `domain_${slug(agent.entitySignature)}_${fieldIndex}`;
    field.fldmdkey = fieldId;
    field.passive = passive;
    field.smds.forEach((media, mediaIndex) => {
      // Reduce active sensing only. Echo media (usage=1) keeps its original radius.
      media.radius = media.frqusage === 8 ? radius * SENSING_RANGE_SCALE : radius;
      media.fldid = fieldId;
      media.modsig = (base + BigInt(fieldIndex * 10 + mediaIndex + 2)).toString();
    });
  });
}

function configureEvtolAutoFlight(agent) {
  const routeKey = agent.waypoints?.[0]?.wpsKey;
  if (!routeKey) throw new Error(`EVTOL ${agent.entitySignature} has no mission route`);
  for (const keyword of ["AutoTakeOff", "AutoFlyTo"]) {
    const action = agent.axns?.find((item) => item.axnKeyword === keyword);
    if (!action) throw new Error(`EVTOL ${agent.entitySignature} is missing ${keyword}`);
    action.axnScript = action.axnScript
      .map((line) => line
        .replace("get();c", "get();")
        .replace('Agent.waypointpacks["evtol_route0"]', `Agent.waypointpacks["${routeKey}"]`))
      .filter((line) => line.trim() !== "var position = Agent._position();");
  }
}

function setCommon(agent, spec, index, camp = CAMP_BLUE) {
  const id = spec.id;
  agent.agentKey = `AGENTKEY_${slug(id)}`;
  agent.agentDesc = `${spec.name}，S02 三目标区同步联合打击测试实例。`;
  agent.entitySignature = id;
  agent.agentName = spec.name;
  agent.agentNameI18n = spec.name;
  agent.agentKeyword = slug(id);
  agent.agentCamp = camp;
  agent.agentCampName = camp === CAMP_BLUE ? "蓝方" : camp === CAMP_RED ? "红方" : "导调方";
  agent.agentType = "Instagent";
  if (agent.model) {
    agent.model = JSON.parse(
      JSON.stringify(agent.model).replaceAll(
        "forest-fire-lavic-scenario/assets/",
        "multi-target-tot-lavic-scenario/assets/",
      ),
    );
  }
  agent.subagents = [];
  agent.doctrines = [];
  agent.bts = [];
  agent.tsmarks = [];
  agent.waypoints = [waypointSet(id, spec.route ?? [[...spec.location, 0]])];
  // ncycles is the engine step divider, not a route-loop sentinel. A negative
  // value is converted to UINT32 and clamped to the maximum divider.
  agent.ncycles = 1;
  if (spec.type === "isr_uav") configureEvtolAutoFlight(agent);
  agent.__index = index;
  return agent;
}

function action(id, keyword, name, params, script, oodaType, description, access = 1) {
  return {
    scriptId: `action_${slug(id)}_${slug(keyword)}`,
    axnKeyword: keyword,
    axnName: keyword,
    axnNameI18n: name,
    i18nLabels: [],
    axnIcon: "",
    vardefs: params,
    scriptLang: 0,
    axnVersion: 1,
    axnActivated: true,
    axnRunningPlan: 0,
    axnAsync: false,
    axnRunningConds: ["return true;"],
    axnScript: script,
    axnViewDetails: [{ axnViewName: "", axnViewKeyword: "" }],
    scriptTalk: [],
    actionTypeOODA: oodaType,
    axnDesc: description,
    access,
  };
}

function actionParam(keyword, type, value, name = keyword) {
  return {
    varKeyword: keyword,
    varName: keyword,
    varSig: keyword,
    varNameI18n: name,
    i18nLabels: [],
    varType: type,
    stdCode: "",
    varSchema: {},
    varDefault: (Array.isArray(value) ? value : [value]).map(String),
    access: 1,
    varDecorator: "",
    varDecoratorSettings: {},
    varIndexCode: 0,
    varUnit: null,
  };
}

function aircraftActions(id) {
  return [
    action(
      id,
      "setAircraftSpeedHeadingHeight",
      "速度航向高度统一控制",
      [actionParam("CommandSpeedMps", "Number", 200, "目标速度"), actionParam("CommandHeadingDeg", "Number", 0, "目标航向"), actionParam("CommandHeightM", "Number", 5000, "目标高度")],
      [
        "Agent.variables[\"commanded_speed_mps\"].set(CommandSpeedMps);",
        "Agent.variables[\"commanded_heading_deg\"].set(CommandHeadingDeg);",
        "Agent.variables[\"commanded_altitude_m\"].set(CommandHeightM);",
        "Agent.variables[\"mission_phase\"].set(\"manual_control\");",
        "var vals=Numbers();",
        "vals.push_back(CommandHeadingDeg);",
        "vals.push_back(CommandHeightM);",
        "vals.push_back(CommandSpeedMps);",
        "Agent.dyn_set_mode(\"refinedAircraftDynamics\", 1, vals, true);",
      ],
      "Control",
      "一次性设置飞行器速度、航向和高度。",
    ),
    action(
      id,
      "flyWaypoints",
      "执行自动航点列",
      [actionParam("params", "Waypoints", [], "航点列")],
      [
        "var vals=Numbers();",
        `var wps=Agent.actions[\"flyWaypoints\"][\"params\"].get();`,
        "for(var i=0;i<wps.size();++i){ var wp=wps[i]; vals.push_back(wp.lon); vals.push_back(wp.lat); vals.push_back(wp.hgt); vals.push_back(wp.speed); }",
        "Agent.variables[\"mission_phase\"].set(\"automatic_navigation\");",
        "Agent.dyn_set_mode(\"refinedAircraftDynamics\", 2, vals, true);",
      ],
      "Navigate",
      "使用精细化飞行器动力学执行航点列。",
    ),
  ];
}

function buildAircraft(spec, index) {
  const agent = setCommon(clone(aircraftBase), spec, index, CAMP_BLUE);
  const dynamicsSettings = JSON.parse(agent.missionableDynamics[0].dynSettings.pluginDefaultSettings);
  dynamicsSettings.dynSettings.maxSpeed = spec.type === "bomber" ? 260 : spec.type === "tanker" ? 220 : 300;
  dynamicsSettings.dynSettings.minSpeed = 40;
  agent.missionableDynamics[0].dynSettings.pluginDefaultSettings = JSON.stringify(dynamicsSettings);
  agent.axns = aircraftActions(spec.id);
  updateFieldIds(agent, index, spec.type === "tanker" ? "空中态势感知" : "末段目标确认", spec.type === "tanker" ? 10000 : 5000, true);
  setVariables(agent, spec.id, [
    { keyword: "runtime_agent_id", value: spec.id },
    { keyword: "side", value: "blue" },
    { keyword: "platform_type", value: spec.type },
    { keyword: "mission_phase", value: "standby" },
    { keyword: "resource_status", value: "ready" },
    { keyword: "payload_ids", value: (spec.payloads ?? []).join(",") },
    { keyword: "payload_remaining", type: "Number", value: (spec.payloads ?? []).length },
    { keyword: "current_target_id", value: "" },
    { keyword: "commanded_heading_deg", type: "Number", value: 0 },
    { keyword: "commanded_altitude_m", type: "Number", value: spec.route[0][2] },
    { keyword: "commanded_speed_mps", type: "Number", value: spec.route[0][3] },
    { keyword: "route_id", value: `route-${spec.id}` },
  ]);
  return agent;
}

function buildUav(spec, index) {
  const agent = setCommon(clone(uavBase), spec, index, CAMP_BLUE);
  const changePlatformParams = agent.axns.find((item) => item.axnName === "ChangePlatformParams");
  if (changePlatformParams) changePlatformParams.axnKeyword = "ChangePlatformParams";
  updateFieldIds(agent, index, "SAR/EO 区域侦察", 15000, true);
  setVariables(agent, spec.id, [
    { keyword: "FlyStatus", type: "Number", value: 0 },
    { keyword: "runtime_agent_id", value: spec.id },
    { keyword: "side", value: "blue" },
    { keyword: "platform_type", value: "isr_uav" },
    { keyword: "mission_phase", value: "searching" },
    { keyword: "resource_status", value: "ready" },
    { keyword: "observation_role", value: "target_detection_and_bda" },
    { keyword: "track_confirmation_ticks", type: "Number", value: 2 },
    { keyword: "track_loss_ticks", type: "Number", value: 4 },
    { keyword: "assigned_zones", value: spec.id.endsWith("01") ? "A,B" : "B,C" },
  ]);
  return agent;
}

function weaponActions(spec) {
  const target = targetById.get(spec.target);
  const [lon, lat, alt] = target.location;
  const locationParams = [
    actionParam("TargetLoc_lon", "Number", lon, "目标经度"),
    actionParam("TargetLoc_lat", "Number", lat, "目标纬度"),
    actionParam("TargetLoc_hgt", "Number", alt, "目标高度"),
    actionParam("TargetLoc_ref", "Number", 1, "目标高度类型"),
    actionParam("TargetLoc_simtime", "Number", 0, "仿真时间"),
    actionParam("TargetAgentId", "String", spec.target, "目标实例 ID"),
    actionParam("LaunchWpk", "String", `route-${spec.id}`, "发射航路包"),
  ];
  if (spec.loiter) {
    return [
      action(spec.id, "launchLoiterMunition", "发射巡飞弹", locationParams, [
        "var num=Numbers(); num.push_back(TargetLoc_lon); num.push_back(TargetLoc_lat); num.push_back(TargetLoc_hgt);",
        "Agent.variables[\"target_agent_id\"].set(TargetAgentId);",
        "Agent.variables[\"munition_status\"].set(\"released\");",
        "Agent._detach(\"LoiterMunition\", LaunchWpk);",
        "Agent.dyn_set_mode(\"LoiterMunition\",0,num);",
      ], "Launch", "巡飞弹脱离载机并飞向目标区。", 0),
      action(spec.id, "loiterInTargetArea", "目标区八字盘旋", [], ["var num=Numbers();", "Agent.variables[\"munition_status\"].set(\"loitering\");", "Agent.dyn_set_mode(\"LoiterMunition\",2,num);"], "Guidance", "在目标区保持盘旋搜索。", 0),
      action(spec.id, "confirmLoiterAttack", "确认巡飞弹攻击", [actionParam("TargetAgentId", "String", spec.target, "目标实例 ID")], ["var num=Numbers();", "Agent.variables[\"target_agent_id\"].set(TargetAgentId);", "Agent.variables[\"munition_status\"].set(\"guiding\");", "Agent.dyn_set_mode(\"LoiterMunition\",1,num);"], "Attack", "对已确认机动目标进入攻击段。", 0),
      action(spec.id, "cancelLoiterAttack", "取消巡飞弹攻击", [], ["var num=Numbers();", "Agent.variables[\"munition_status\"].set(\"aborted\");", "Agent.dyn_set_mode(\"LoiterMunition\",3,num);"], "Abort", "目标证据不足或进入禁打条件时取消攻击。", 0),
      action(spec.id, "retargetLoiterMunition", "巡飞弹改靶", locationParams.slice(0, 6), ["var num=Numbers(); num.push_back(TargetLoc_lon); num.push_back(TargetLoc_lat); num.push_back(TargetLoc_hgt);", "Agent.variables[\"target_agent_id\"].set(TargetAgentId);", "Agent.variables[\"retarget_count\"].set(Agent.variables[\"retarget_count\"].get()*1+1);", "Agent.dyn_set_mode(\"LoiterMunition\",31,num);"], "Guidance", "更新巡飞弹目标参数。", 0),
    ];
  }
  return [
    action(spec.id, "launchWeapon", "发射制导武器", locationParams, [
      "var target=Location(TargetLoc_lon,TargetLoc_lat,TargetLoc_hgt,TargetLoc_ref,TargetLoc_simtime);",
      "Agent.variables[\"targetlocation\"].set(target);",
      "Agent.variables[\"target_agent_id\"].set(TargetAgentId);",
      "Agent.variables[\"munition_status\"].set(\"released\");",
      "var num=Numbers(); num.push_back(TargetLoc_lon); num.push_back(TargetLoc_lat); num.push_back(TargetLoc_hgt);",
      "Agent._set_speed(420.0);",
      "Agent._detach(\"MissionDynamicsDefault\", LaunchWpk);",
      "Agent.dyn_set_mode(\"MissionDynamicsDefault\",0,num);",
    ], "Launch", "武器脱离载机并进入目标跟踪动力学。", 0),
    action(spec.id, "changeWeaponTarget", "制导武器改靶", locationParams.slice(0, 6), [
      "var target=Location(TargetLoc_lon,TargetLoc_lat,TargetLoc_hgt,TargetLoc_ref,TargetLoc_simtime);",
      "Agent.variables[\"targetlocation\"].set(target);",
      "Agent.variables[\"target_agent_id\"].set(TargetAgentId);",
      "Agent.variables[\"munition_status\"].set(\"guiding\");",
      "Agent.variables[\"retarget_count\"].set(Agent.variables[\"retarget_count\"].get()*1+1);",
      "var num=Numbers(); num.push_back(TargetLoc_lon); num.push_back(TargetLoc_lat); num.push_back(TargetLoc_hgt);",
      "Agent.dyn_set_mode(\"MissionDynamicsDefault\",31,num);",
      "Agent.dyn_set_mode(\"MissionDynamicsDefault\",30,num);",
    ], "Guidance", "更新飞行中武器的目标位置。", 0),
    action(spec.id, "selfDestroyWeapon", "武器自毁", [], ["var num=Numbers();", "Agent.dyn_set_mode(\"MissionDynamicsDefault\",1,num);", "Agent.variables[\"munition_status\"].set(\"self_destroyed\");", "Agent._set_speed(0.0);", "Agent.action_do(\"LifeSpanInvalidStopStepClearRes\",1000);"], "SelfDestroy", "异常或取消任务时自毁。", 0),
    action(spec.id, "LifeSpanInvalidStopStepClearRes", "生命周期失效并清除", [], ["Agent.variables[\"munition_status\"].set(\"recycled\");", "Agent._recycle();"], "Recycle", "回收武器实例。", 0),
  ];
}

function buildWeapon(spec, index) {
  const carrier = platforms.find((platform) => platform.id === spec.carrier);
  const target = targetById.get(spec.target);
  const route = [[...carrier.route[0].slice(0, 3), 0], [...target.location, spec.loiter ? 240 : 420]];
  const agent = setCommon(clone(weaponBase), { ...spec, name: `${spec.type === "loiter_munition" ? "蓝方巡飞弹" : spec.type === "cruise_missile" ? "蓝方巡航弹" : "蓝方精确制导弹"} ${spec.id.split("-").at(-1)}`, route }, index, CAMP_BLUE);
  agent.axns = weaponActions(spec);
  if (spec.loiter) {
    agent.missionableDynamics = clone(loiterDynamics.missionableDynamics);
    agent.initDynamics = loiterDynamics.initDynamics;
  } else {
    const settings = JSON.parse(agent.missionableDynamics[0].dynSettings.pluginDefaultSettings);
    settings.dynSettings.missileConfigs.missile_type = spec.type;
    settings.dynSettings.missileConfigs.max_speed = spec.type === "cruise_missile" ? 300 : 500;
    settings.dynSettings.targetState0 = { target_longitude: target.location[0], target_latitude: target.location[1], target_altitude: target.location[2] };
    agent.missionableDynamics[0].dynSettings.pluginDefaultSettings = JSON.stringify(settings);
  }
  setVariables(agent, spec.id, [
    { keyword: "runtime_agent_id", value: spec.id },
    { keyword: "side", value: "blue" },
    { keyword: "platform_type", value: "munition" },
    { keyword: "munition_type", value: spec.type },
    { keyword: "carrier_agent_id", value: spec.carrier },
    { keyword: "target_agent_id", value: spec.target },
    { keyword: "munition_status", value: "mounted" },
    { keyword: "targetlocation", type: "Location", value: [...target.location, 1, 0] },
    { keyword: "launch_waypoint_pack", value: `route-${spec.id}` },
    { keyword: "hit_radius_m", type: "Number", value: target.radius },
    { keyword: "retarget_count", type: "Number", value: 0 },
    { keyword: "planned_window_start_s", type: "Number", value: target.window[0] },
    { keyword: "planned_window_end_s", type: "Number", value: target.window[1] },
  ]);
  return agent;
}

function targetHitOoda(spec) {
  const weaponVars = [0, 1, 2, 3].map((index) => `accepted_weapon_${index + 1}_id`);
  return {
    scriptId: `ooda_${slug(spec.id)}_hit_assessment`,
    oodaName: "multiTargetHitAssessment",
    oodaNameI18n: "多目标打击命中判定",
    scriptLang: 0,
    oodaVersion: 1,
    oodaActivated: true,
    oodaUsageFilter: 3,
    oodaScript: [
      "// 目标仅根据进入命中半径的合法武器实例推进毁伤，按武器 ID 去重。",
      "if(Agent.event.aid == Agent.event.self_id || Agent.event.event_type == E_EVENT_MODE_REMOVE){ return; }",
      "var state=Agent.variables[\"target_status\"].get();",
      "if(state == \"destroyed\" || state == \"disabled\" || state == \"decoy_hit\"){ return; }",
      "var radius=Agent.variables[\"hit_radius_m\"].get()*1;",
      "if(Agent.event.abdist > radius){ return; }",
      "var eventAid=Agent.event.aid; var eventModSig=Agent.event.modsig; var hitId=\"\";",
      ...weaponVars.flatMap((keyword, index) => [
        `var accepted${index + 1}=Agent.variables[\"${keyword}\"].get();`,
        `${index === 0 ? "if" : "else if"}(accepted${index + 1} != \"\" && (eventAid == accepted${index + 1} || eventModSig == accepted${index + 1})){ hitId=accepted${index + 1}; }`,
      ]),
      "else { return; }",
      "var hitOne=Agent.variables[\"hit_weapon_1_id\"].get(); var hitTwo=Agent.variables[\"hit_weapon_2_id\"].get();",
      "if(hitId == hitOne || hitId == hitTwo){ return; }",
      "var current=Agent.variables[\"received_hits\"].get()*1; var next=current+1;",
      "if(hitOne == \"\"){ Agent.variables[\"hit_weapon_1_id\"].set(hitId); } else { Agent.variables[\"hit_weapon_2_id\"].set(hitId); }",
      "Agent.variables[\"received_hits\"].set(next); Agent.variables[\"last_hit_weapon_id\"].set(hitId);",
      "var required=Agent.variables[\"required_hits\"].get()*1;",
      "if(next >= required){",
      "  var finalState=Agent.variables[\"neutralized_status\"].get();",
      "  Agent.variables[\"target_status\"].set(finalState); Agent.variables[\"mission_phase\"].set(\"neutralized\");",
      "} else { Agent.variables[\"target_status\"].set(\"damaged\"); Agent.variables[\"mission_phase\"].set(\"awaiting_restrike\"); }",
    ],
    scriptTalk: [],
    oodaDesc: "使用目标当前距离、合法武器白名单和武器 ID 去重推进毁伤状态；外部指挥不能直接写入毁伤结果。",
  };
}

function vehicleActions(id) {
  return [
    action(id, "shiftVehicleRoute", "切换车辆路线", [actionParam("params", "Waypoints", [], "地面航点列")], [
      "var vals=Numbers();",
      `var wps=Agent.actions[\"shiftVehicleRoute\"][\"params\"].get();`,
      "for(var i=0;i<wps.size();++i){ var wp=wps[i]; vals.push_back(wp.lon); vals.push_back(wp.lat); }",
      "Agent.variables[\"mission_phase\"].set(\"relocating\");",
      "Agent.dyn_set_mode(\"vehicleSimple\",2,vals,true);",
    ], "Navigate", "机动发射车切换闭合道路路线。"),
  ];
}

function restrictEchoToOpposingIff(echoOoda) {
  const lines = echoOoda.oodaScript;
  const conditionIndex = lines.findIndex((line) => line.includes("Agent.event.aid == Agent.event.self_id"));
  const closingIndex = lines.findIndex((line, index) => index > conditionIndex && line.trim() === "}");
  if (conditionIndex < 0 || closingIndex < 0) {
    throw new Error(`Echo OODA ${echoOoda.scriptId} is missing the expected self-detection guard`);
  }
  const startIndex = conditionIndex > 0 && lines[conditionIndex - 1].includes("排除自身")
    ? conditionIndex - 1
    : conditionIndex;
  lines.splice(
    startIndex,
    closingIndex - startIndex + 1,
    "// a_iffcode 是发现者阵营，self_iffcode 是当前被发现实例阵营；同阵营不生成回波。",
    "if(Agent.event.a_iffcode == Agent.event.self_iffcode)",
    "{",
    "    return;",
    "}",
  );
}

function buildTarget(spec, index) {
  const agent = setCommon(clone(targetBase), spec, index, CAMP_RED);
  agent.agentDesc = `${spec.name}，目标类型 ${spec.type}，需要 ${spec.requiredHits} 枚不同合法武器在 ${spec.radius} 米内命中。`;
  updateFieldIds(agent, index, spec.type === "decoy" ? "诱饵目标回波" : "作战目标回波", 300, false);
  agent.oodas = [agent.oodas.find((ooda) => ooda.oodaName === "生成回波"), targetHitOoda(spec)].filter(Boolean);
  const echoOoda = agent.oodas.find((ooda) => ooda.oodaName === "生成回波");
  if (echoOoda) {
    const fieldKeyword = agent.fldmds[0].fldmdkwd;
    echoOoda.scriptId = `ooda_${slug(spec.id)}_echo`;
    restrictEchoToOpposingIff(echoOoda);
    echoOoda.oodaScript = echoOoda.oodaScript.map((line) =>
      line.includes('var fldkey =') ? `var fldkey = "${fieldKeyword}";` : line,
    );
  }
  agent.axns = (agent.axns ?? []).filter((item) => item.axnKeyword === "LifeSpanInvalidStopStepClearRes" || item.axnKeyword === "Recycle");
  if (spec.mobile) {
    agent.missionableDynamics = clone(vehicleDynamics.missionableDynamics);
    agent.initDynamics = vehicleDynamics.initDynamics;
    agent.axns.push(...vehicleActions(spec.id));
  }
  const acceptedWeapons = [...spec.weapons, "", "", ""].slice(0, 4);
  setVariables(agent, spec.id, [
    { keyword: "runtime_agent_id", value: spec.id },
    { keyword: "side", value: "red" },
    { keyword: "platform_type", value: spec.type },
    { keyword: "mission_phase", value: spec.mobile ? "relocating" : "active" },
    { keyword: "resource_status", value: "available" },
    { keyword: "target_status", value: spec.type === "decoy" ? "decoy_active" : "intact" },
    { keyword: "neutralized_status", value: spec.state },
    { keyword: "required_hits", type: "Number", value: spec.requiredHits },
    { keyword: "received_hits", type: "Number", value: 0 },
    { keyword: "hit_radius_m", type: "Number", value: spec.radius },
    { keyword: "accepted_weapon_1_id", value: acceptedWeapons[0] },
    { keyword: "accepted_weapon_2_id", value: acceptedWeapons[1] },
    { keyword: "accepted_weapon_3_id", value: acceptedWeapons[2] },
    { keyword: "accepted_weapon_4_id", value: acceptedWeapons[3] },
    { keyword: "hit_weapon_1_id", value: "" },
    { keyword: "hit_weapon_2_id", value: "" },
    { keyword: "last_hit_weapon_id", value: "" },
    { keyword: "objective_contribution", type: "Number", value: spec.objective },
    { keyword: "planned_window_start_s", type: "Number", value: spec.window[0] },
    { keyword: "planned_window_end_s", type: "Number", value: spec.window[1] },
    { keyword: "track_classification", value: spec.type === "decoy" ? "unknown_tel_like" : spec.type },
    { keyword: "track_confidence", type: "Number", value: 0 },
  ]);
  return agent;
}

function buildSupport(spec, index) {
  const agent = setCommon(clone(supportBase), spec, index, CAMP_NPC);
  setVariables(agent, spec.id, [
    { keyword: "runtime_agent_id", value: spec.id },
    { keyword: "side", value: "neutral" },
    { keyword: "platform_type", value: spec.type },
    { keyword: "based_aircraft", value: platforms.filter((item) => item.type !== "airbase").map((item) => item.id).join(",") },
  ]);
  return agent;
}

const agents = [];
let index = 1;
for (const platform of platforms) {
  if (platform.type === "airbase") agents.push(buildSupport(platform, index++));
  else if (platform.type === "isr_uav") agents.push(buildUav(platform, index++));
  else agents.push(buildAircraft(platform, index++));
}
for (const weapon of weapons) agents.push(buildWeapon(weapon, index++));
for (const target of targets) agents.push(buildTarget(target, index++));

for (const agent of agents) {
  const autonomousUav = autoStartUavs.has(agent.entitySignature);
  setVariableValue(agent, "startup_control", "String", autonomousUav ? "uav_autonomous" : "runtime_agent");
  if (runtimeControlledMovers.has(agent.entitySignature)) {
    setVariableValue(agent, "mission_phase", "String", "awaiting_runtime_command");
    if (agent.vardefs.some((item) => item.varKeyword === "commanded_speed_mps")) {
      setVariableValue(agent, "commanded_speed_mps", "Number", 0);
    }
  }
  if (agent.model) {
    agent.model.sig = `asset_s02_${slug(agent.entitySignature)}`;
    agent.model.modelName = `${agent.agentName} S02 模型`;
  }
  for (const item of agent.axns ?? []) {
    item.scriptId = `action_s02_${slug(agent.entitySignature)}_${slug(item.axnKeyword)}`;
  }
  for (const item of agent.oodas ?? []) {
    item.scriptId = `ooda_s02_${slug(agent.entitySignature)}_${slug(item.oodaName)}`;
  }
}

function instanceFromAgent(agent) {
  const weapon = weapons.find((item) => item.id === agent.entitySignature);
  return {
    agentKey: agent.agentKey,
    agentDesc: agent.agentDesc,
    waypoints: clone(agent.waypoints),
    modelUrlSymbols: clone(agent.modelUrlSymbols ?? []),
    instanceName: agent.agentName,
    asmParentPath: weapon ? `${weapon.carrier}/${weapon.id}` : agent.entitySignature,
    agentId: agent.entitySignature,
    agentInstId: agent.entitySignature,
    agentKeyword: agent.agentKeyword,
    agentName: agent.agentName,
    agentCamp: agent.agentCamp,
    agentNameI18n: agent.agentNameI18n,
    agentType: "Instagent",
    modelUrlSlim: agent.modelUrlSlim ?? "",
    modelUrlFat: agent.modelUrlFat ?? "",
    modelUrlPAK: agent.modelUrlPAK ?? "",
    modelUrlMedium: agent.modelUrlMedium ?? "",
    doctrines: [],
    iffcode: agent.agentCamp === CAMP_BLUE ? "100000001" : agent.agentCamp === CAMP_RED ? "200000001" : "000000000",
    clusterCodes: [],
    ncycles: agent.ncycles,
    agentJetdsCodes: [],
    instanceNodeType: weapon ? 2 : 0,
    locatable: true,
    missionable: agent.missionable,
    vardefs: clone(agent.vardefs),
    varpool: clone(agent.varpool),
  };
}

function patternAgentFromAgent(agent, order) {
  const weapon = weapons.find((item) => item.id === agent.entitySignature);
  const first = agent.waypoints[0].wps[0];
  return {
    agentKey: agent.agentKey,
    agentId: agent.entitySignature,
    instanceName: agent.agentName,
    agentInstId: agent.entitySignature,
    agentEntityId: agent.entitySignature,
    agentLabel: `${agent.agentCampName};${agent.agentKeyword}`,
    agentNote: agent.agentDesc,
    agentIcon: agent.modelUrlSymbols?.[0]?.symbolName ?? "",
    asmParentPath: weapon ? `${weapon.carrier}/${weapon.id}` : agent.entitySignature,
    azimuth: 0,
    speed0: autoStartUavs.has(agent.entitySignature) ? first.speed : 0,
    iffcode: agent.agentCamp === CAMP_BLUE ? "100000001" : agent.agentCamp === CAMP_RED ? "200000001" : "000000000",
    clusterCodes: [],
    waypointsIndexActive: 0,
    waypoints: clone(agent.waypoints),
    ncycles: agent.ncycles,
    order,
  };
}

for (const agent of agents) delete agent.__index;

const patternSig = "pttn_multi_target_tot_s02";
const patternAgents = agents.map(patternAgentFromAgent);
const exportScenario = [{
  simulation: {
    simulationSig: "sostep_multi_target_tot_s02",
    simulationName: "S02 三目标区同步联合打击",
    simulationNameI18n: "S02 Multi-Target Time-on-Target Strike",
    simulationStatus: "Unstart",
    simulationRunType: "simulation",
    simulationNote: "39 个 Instagent 组成的多平台、多目标、资源约束、时间窗、机动目标改靶和 BDA 测试想定。",
    simulationNoteI18n: "A 39-instagent multi-platform strike scenario covering target dependencies, constrained weapons, time windows, mobile-target retargeting, decoys, and BDA.",
    businessType: "1",
    runningPatterns: [{
      patternSigRef: patternSig,
      patternAgentUpdates: agents.map((agent) => ({
        patternAgentInstId: agent.entitySignature,
        patternAgentInstWaypoints: [agent.waypoints[0].wpsKey],
        patternAgentAzimuth: 0,
      })),
    }],
    formations: [],
    weatherModel: [],
    buildings: [],
    iconUrl: "",
  },
  agentInstances: agents.map(instanceFromAgent),
  agentRunningPatterns: [{
    patternSig,
    patternName: "S02 三目标区同步联合打击运行样式",
    patternNameI18n: "S02 Multi-Target TOT Running Pattern",
    patternNote: "A 区雷达压制、B 区机场打击、C 区指挥节点与机动 TEL 打击。",
    patternAgents,
    timelines: [],
  }],
  agents,
}];

const manifest = {
  scenario: "S02 三目标区同步联合打击",
  counts: { total: 39, platforms: 10, weapons: 18, targets: 11 },
  ids: {
    platforms: platforms.map((item) => item.id),
    weapons: weapons.map((item) => item.id),
    targets: targets.map((item) => item.id),
  },
  parentPaths: Object.fromEntries(weapons.map((item) => [item.id, `${item.carrier}/${item.id}`])),
  autoStartUavs: [...autoStartUavs],
  targetRequirements: Object.fromEntries(targets.map((item) => [item.id, {
    requiredHits: item.requiredHits,
    hitRadiusM: item.radius,
    objectiveContribution: item.objective,
    acceptedWeapons: item.weapons,
    window: item.window,
  }])),
  routePointCounts: Object.fromEntries([...platforms, ...targets].map((item) => [item.id, (item.route ?? [[...item.location, 0]]).length])),
};

fs.writeFileSync(outputPath, `${JSON.stringify(exportScenario, null, 2)}\n`);
fs.writeFileSync(manifestPath, `${JSON.stringify(manifest, null, 2)}\n`);
console.log(`Generated ${outputPath}`);
console.log(`Generated ${manifestPath}`);
console.log(`Instances: ${agents.length}`);
