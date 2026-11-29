#!/usr/bin/env bash
set -euo pipefail

SCRIPT_DIR=$(cd -- "$(dirname -- "${BASH_SOURCE[0]}")" && pwd)
DEPLOY_ROOT=$(cd -- "$SCRIPT_DIR/../.." && pwd)
ENV_FILE="${ENV_FILE:-$DEPLOY_ROOT/.env.dev}"

if [[ ! -f "$ENV_FILE" ]]; then
  echo "Missing env file: $ENV_FILE" >&2
  exit 1
fi

INSTANCE_COUNT="${INSTANCE_COUNT:-64}"
GRID_COLUMNS="${GRID_COLUMNS:-8}"
GRID_SPACING_M="${GRID_SPACING_M:-60}"
START_ALT_M="${START_ALT_M:-80}"
SEED_BASE_PX4_CTBR="${SEED_BASE_PX4_CTBR:-1}"

if (( INSTANCE_COUNT <= 50 )); then
  echo "INSTANCE_COUNT must be greater than 50; got $INSTANCE_COUNT" >&2
  exit 1
fi

if (( GRID_COLUMNS <= 0 )); then
  echo "GRID_COLUMNS must be greater than 0; got $GRID_COLUMNS" >&2
  exit 1
fi

if [[ "$SEED_BASE_PX4_CTBR" == "1" ]]; then
  echo "Seeding base PX4 CTBR agent template..."
  "$SCRIPT_DIR/seed-px4-ctbr-scenario.sh" >/dev/null
fi

set -a
# shellcheck disable=SC1090
. "$ENV_FILE"
set +a

MONGO_CONTAINER="${MONGO_CONTAINER:-lavic-dev-mongo}"
MONGO_DATABASE="${MONGO_DATABASE:-lavic}"
MONGO_AUTH_DATABASE="${MONGO_AUTH_DATABASE:-$MONGO_DATABASE}"
MONGO_APP_USERNAME="${MONGO_APP_USERNAME:-lavic}"
MONGO_APP_PASSWORD="${MONGO_APP_PASSWORD:?Set MONGO_APP_PASSWORD in ${ENV_FILE}}"
MONGO_URI="mongodb://${MONGO_APP_USERNAME}:${MONGO_APP_PASSWORD}@127.0.0.1:27017/${MONGO_DATABASE}?authSource=${MONGO_AUTH_DATABASE}"

docker exec \
  -e INSTANCE_COUNT="$INSTANCE_COUNT" \
  -e GRID_COLUMNS="$GRID_COLUMNS" \
  -e GRID_SPACING_M="$GRID_SPACING_M" \
  -e START_ALT_M="$START_ALT_M" \
  -i "$MONGO_CONTAINER" \
  mongosh "$MONGO_URI" --quiet --file /dev/stdin <<'MONGO_JS'
const instanceCount = Number(process.env.INSTANCE_COUNT || 64);
const gridColumns = Number(process.env.GRID_COLUMNS || 8);
const gridSpacingM = Number(process.env.GRID_SPACING_M || 60);
const startAltM = Number(process.env.START_ALT_M || 80);

if (!Number.isFinite(instanceCount) || instanceCount <= 50) {
  throw new Error(`INSTANCE_COUNT must be greater than 50; got ${process.env.INSTANCE_COUNT}`);
}
if (!Number.isFinite(gridColumns) || gridColumns <= 0) {
  throw new Error(`GRID_COLUMNS must be greater than 0; got ${process.env.GRID_COLUMNS}`);
}
if (!Number.isFinite(gridSpacingM) || gridSpacingM <= 0) {
  throw new Error(`GRID_SPACING_M must be greater than 0; got ${process.env.GRID_SPACING_M}`);
}
if (!Number.isFinite(startAltM)) {
  throw new Error(`START_ALT_M must be numeric; got ${process.env.START_ALT_M}`);
}

const userId = "229023529002975232";
const user = db.LoginUser.findOne({_id: userId}) || db.LoginUser.findOne({});
if (!user) {
  throw new Error("No LoginUser found; start the LaViC backend bootstrap first.");
}

const tenantIds = Array.isArray(user.tenantId) && user.tenantId.length > 0
  ? user.tenantId
  : ["000000", "000010"];

function pad2(value) {
  return String(value).padStart(2, "0");
}

function pad3(value) {
  return String(value).padStart(3, "0");
}

function nowText() {
  const now = new Date();
  return `${now.getFullYear()}-${pad2(now.getMonth() + 1)}-${pad2(now.getDate())} ${pad2(now.getHours())}:${pad2(now.getMinutes())}:${pad2(now.getSeconds())}`;
}

function deepClone(value) {
  return value == null ? value : JSON.parse(JSON.stringify(value));
}

const displayName = user.name && user.username
  ? `${user.name}(${user.username})`
  : (user.username || user._id);

const audit = {
  createdById: user._id,
  createdBy: displayName,
  createdOn: nowText(),
  updatedOn: nowText(),
  updatedBy: displayName,
  updatedById: user._id,
  startTime: nowText(),
  startBy: displayName,
  startById: user._id
};

const agentKey = "AGENTKEY_PX4_CTBR_TEST";
const templateAgentId = "240000000000000101";
const patternSig = "pttn_px4_ctbr_load_64";
const simulationSig = "sostep_px4_ctbr_load_64";
const doeConfigSig = "doecfg_px4_ctbr_load_64";
const doeResultSig = "doeinst_px4_ctbr_load_64";
const simulationName = "PX4 CTBR Load Test 64";
const baseLon = 120.29028593485106;
const baseLat = 23.271775093915934;
const metersPerDegLat = 111319.5;
const metersPerDegLon = metersPerDegLat * Math.cos(baseLat * Math.PI / 180);

const baseAgent = db.Agent.findOne({_id: agentKey});
if (!baseAgent) {
  throw new Error("Base PX4 CTBR Agent is missing. Run seed-px4-ctbr-scenario.sh first.");
}

const templateInstance = db.AgentInstance.findOne({_id: templateAgentId});
if (!templateInstance) {
  throw new Error("Base PX4 CTBR AgentInstance is missing. Run seed-px4-ctbr-scenario.sh first.");
}

const baseDynamics = deepClone(
  Array.isArray(baseAgent.missionableDynamics) && baseAgent.missionableDynamics.length > 0
    ? baseAgent.missionableDynamics
    : templateInstance.missionableDynamics
);

if (!Array.isArray(baseDynamics) || baseDynamics.length === 0) {
  throw new Error("Base PX4 CTBR dynamics settings are missing.");
}

const blueIff = templateInstance.iffcode || "227416402158235648";
const clusterCodes = Array.isArray(templateInstance.clusterCodes) && templateInstance.clusterCodes.length > 0
  ? templateInstance.clusterCodes
  : ["g#000000000"];

function instanceId(idx) {
  return `240000000000010${pad3(idx)}`;
}

function waypointPack(idx, lon, lat, yaw) {
  return {
    wpsKey: `PX4_CTBR_LOAD_${pad3(idx)}_ROUTE`,
    wpsUsage: "load-test",
    wpsKeyword: `px4_ctbr_load_${pad3(idx)}`,
    wpsFrame: 0,
    wps: [
      {
        wpsCore: [lon, lat, startAltM, 1, yaw],
        useExt: 0,
        speed: 0,
        roll: 0,
        pitch: 0,
        yaw,
        yawEx: 0
      },
      {
        wpsCore: [lon, lat, startAltM, 1, yaw],
        useExt: 0,
        speed: 0,
        roll: 0,
        pitch: 0,
        yaw,
        yawEx: 0
      }
    ],
    wpsGenPOIs: [],
    wpsPathPlanner: "",
    wpsGenFences: [],
    wpsGenTimeConsumed: 0,
    wpsTalk: []
  };
}

const rows = Math.ceil(instanceCount / gridColumns);
const patternAgents = [];
const patternAgentUpdates = [];
const activeAgentIds = [];

for (let i = 0; i < instanceCount; i += 1) {
  const idx = i + 1;
  const agentId = instanceId(idx);
  const row = Math.floor(i / gridColumns);
  const col = i % gridColumns;
  const eastM = (col - (gridColumns - 1) / 2) * gridSpacingM;
  const northM = (row - (rows - 1) / 2) * gridSpacingM;
  const lon = baseLon + eastM / metersPerDegLon;
  const lat = baseLat + northM / metersPerDegLat;
  const yaw = (i % 4) * 90;
  const route = waypointPack(idx, lon, lat, yaw);
  const instanceName = `PX4 CTBR Load ${pad3(idx)}`;
  const label = `PX4CTBR_LOAD_${pad3(idx)}`;

  activeAgentIds.push(agentId);

  db.AgentInstance.replaceOne(
    {_id: agentId},
    {
      ...deepClone(templateInstance),
      _id: agentId,
      agentKey,
      agentDesc: baseAgent.agentDesc || templateInstance.agentDesc,
      waypoints: [route],
      modelUrlSymbols: deepClone(baseAgent.modelUrlSymbols || templateInstance.modelUrlSymbols || []),
      instanceName,
      asmParentPath: agentId,
      agentInstId: "",
      agentOffsetKey: "",
      agentKeyword: baseAgent.agentKeyword || templateInstance.agentKeyword || "PX4CTBRTest",
      asmKey: "",
      agentName: baseAgent.agentName || templateInstance.agentName || "PX4 CTBR Quadrotor Test",
      agentCamp: baseAgent.agentCamp || templateInstance.agentCamp || "BLUE",
      agentNameI18n: baseAgent.agentNameI18n || templateInstance.agentNameI18n || "PX4 CTBR Quadrotor Test",
      agentType: baseAgent.agentType || templateInstance.agentType || "Instagent",
      modelUrlSlim: baseAgent.modelUrlSlim || templateInstance.modelUrlSlim || "",
      modelUrlFat: baseAgent.modelUrlFat || templateInstance.modelUrlFat || "",
      modelUrlPAK: baseAgent.modelUrlPAK || templateInstance.modelUrlPAK || "",
      modelUrlMedium: baseAgent.modelUrlMedium || templateInstance.modelUrlMedium || "",
      doctrines: deepClone(baseAgent.doctrines || templateInstance.doctrines || []),
      iffcode: blueIff,
      clusterCodes: deepClone(clusterCodes),
      ncycles: baseAgent.ncycles || templateInstance.ncycles || 1,
      agentJetdsCodes: deepClone(baseAgent.agentJetdsCodes || templateInstance.agentJetdsCodes || []),
      instanceNodeType: templateInstance.instanceNodeType || 0,
      freelanceable: false,
      freelanceableDynamics: [],
      locatable: false,
      locatableDynamics: [],
      navigatable: false,
      navigatableDynamics: [],
      missionable: true,
      missionableDynamics: deepClone(baseDynamics),
      vardefs: deepClone(baseAgent.vardefs || templateInstance.vardefs || []),
      varpool: deepClone(baseAgent.varpool || templateInstance.varpool || []),
      audit,
      _class: "com.gaea.agentinst.pojo.AgentInstance"
    },
    {upsert: true}
  );

  patternAgents.push({
    agentKey,
    agentId,
    instanceName,
    agentInstId: "",
    agentEntityId: "",
    agentLabel: label,
    agentNote: "PX4 CTBR multi-instance load-test entity.",
    agentIcon: "",
    asmParentPath: agentId,
    azimuth: yaw,
    speed0: 0,
    iffcode: blueIff,
    clusterCodes: deepClone(clusterCodes),
    waypointsIndexActive: 0,
    waypoints: [route],
    ncycles: baseAgent.ncycles || templateInstance.ncycles || 1,
    freelanceable: false,
    freelanceableDynamics: [],
    locatable: false,
    locatableDynamics: [],
    navigatable: false,
    navigatableDynamics: [],
    missionable: true,
    missionableDynamics: deepClone(baseDynamics),
    order: Date.now() + i
  });

  patternAgentUpdates.push({
    patternAgentInstId: agentId,
    patternAgentInstWaypoints: null,
    patternAgentAzimuth: yaw
  });
}

db.AgentRunningPattern.replaceOne(
  {_id: patternSig},
  {
    _id: patternSig,
    patternName: "PX4 CTBR 64-Instance Load Pattern",
    patternNameI18n: "PX4 CTBR 64-Instance Load Pattern",
    patternNote: `Load-test pattern with ${instanceCount} PX4 CTBR multicopter entities arranged on a ${gridSpacingM} m grid.`,
    patternAgents,
    timelines: [],
    audit,
    _class: "com.gaea.agentpattern.pojo.AgentRunningPattern"
  },
  {upsert: true}
);

db.Simulation.replaceOne(
  {_id: simulationSig},
  {
    _id: simulationSig,
    simulationName,
    iconUrl: "",
    simulationNameI18n: simulationName,
    i18nLabels: {uuid: "", transtgt: ""},
    selected: false,
    selectedUser: [],
    simulationStatus: "Unstart",
    simulationRunType: "simulation",
    simulationNote: `Standalone local scenario for high-speed PX4 CTBR runtime testing with ${instanceCount} entities.`,
    simulationNoteI18n: "",
    runningPatterns: [
      {
        patternSigRef: patternSig,
        patternAgentUpdates
      }
    ],
    audit,
    bindTenants: tenantIds,
    formations: [],
    evalSysPlanSigs: [],
    weatherModel: [],
    buildings: [],
    version: "0.1.0",
    updateUser: displayName,
    updateTime: audit.updatedOn,
    simulationTag: null,
    useCount: 0,
    businessType: "2",
    _class: "com.gaea.simulation.pojo.Simulation"
  },
  {upsert: true}
);

for (const tenantId of tenantIds) {
  db.TenantSimulation.replaceOne(
    {_id: `ts_px4_ctbr_load_64_${tenantId}`},
    {
      _id: `ts_px4_ctbr_load_64_${tenantId}`,
      tenantId,
      simulationId: simulationSig,
      simulationName,
      _class: "com.gaea.user.pojo.TenantSimulation"
    },
    {upsert: true}
  );
}

db.Doe.replaceOne(
  {_id: doeConfigSig},
  {
    _id: doeConfigSig,
    attachedScenarioSig: simulationSig,
    scenarioName: simulationName,
    topic: simulationName,
    background: "Local PX4 CTBR multi-instance load-test scenario.",
    purpose: `Verify high-speed LaViC runtime behavior with ${instanceCount} PX4 CTBR entities.`,
    samplingMethod: "Taguchi",
    factorDesign: "Uniform",
    optimizationMethod: 0,
    doEParams: [],
    maxSample: 1,
    varSelections: [],
    isSingleton: true,
    audit,
    bindTenants: tenantIds,
    doeStatus: "Unstart",
    _class: "com.gaea.doe.pojo.DoEConfig"
  },
  {upsert: true}
);

db.DoeResult.replaceOne(
  {_id: doeResultSig},
  {
    _id: doeResultSig,
    attachedDoEConfigSig: doeConfigSig,
    varSamples: [],
    refValue: 0,
    audit,
    _class: "com.gaea.doe.pojo.DoeResult"
  },
  {upsert: true}
);

printjson({
  ok: true,
  simulationSig,
  patternSig,
  agentKey,
  instanceCount,
  firstAgentId: activeAgentIds[0],
  lastAgentId: activeAgentIds[activeAgentIds.length - 1],
  gridColumns,
  gridRows: rows,
  gridSpacingM,
  startAltM,
  tenantIds
});
MONGO_JS
