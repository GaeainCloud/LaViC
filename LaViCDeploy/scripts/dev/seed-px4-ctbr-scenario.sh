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
MONGO_APP_USERNAME="${MONGO_APP_USERNAME:-lavic}"
MONGO_APP_PASSWORD="${MONGO_APP_PASSWORD:?Set MONGO_APP_PASSWORD in ${ENV_FILE}}"
MONGO_URI="mongodb://${MONGO_APP_USERNAME}:${MONGO_APP_PASSWORD}@127.0.0.1:27017/${MONGO_DATABASE}?authSource=${MONGO_AUTH_DATABASE}"

docker exec -i "$MONGO_CONTAINER" mongosh "$MONGO_URI" --quiet --file /dev/stdin <<'MONGO_JS'
const userId = "229023529002975232";
const user = db.LoginUser.findOne({_id: userId}) || db.LoginUser.findOne({});
if (!user) {
  throw new Error("No LoginUser found; start the LaViC backend bootstrap first.");
}

const tenantIds = Array.isArray(user.tenantId) && user.tenantId.length > 0
  ? user.tenantId
  : ["000000", "000010"];

function pad(value) {
  return String(value).padStart(2, "0");
}

function nowText() {
  const now = new Date();
  return `${now.getFullYear()}-${pad(now.getMonth() + 1)}-${pad(now.getDate())} ${pad(now.getHours())}:${pad(now.getMinutes())}:${pad(now.getSeconds())}`;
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
const agentId = "240000000000000101";
const patternSig = "pttn_px4_ctbr_test_manual";
const simulationSig = "sostep_px4_ctbr_test_manual";
const doeConfigSig = "doecfg_px4_ctbr_test_manual";
const doeResultSig = "doeinst_px4_ctbr_test_manual";
const simulationName = "PX4 CTBR Test Scenario";
const instanceName = "PX4 CTBR Quadrotor 01";
const blueIff = "227416402158235648";

function numberVar(keyword, name, value) {
  return {
    varKeyword: keyword,
    varName: name,
    varSig: `Var_${keyword}`,
    varNameI18n: keyword,
    i18nLabels: [],
    varType: "Number",
    stdCode: "",
    varSchema: {},
    varDefault: [String(value)],
    access: 1,
    varDecorator: "",
    varDecoratorSettings: {}
  };
}

function action(scriptId, keyword, name, vardefs, script, desc) {
  return {
    scriptId,
    axnKeyword: keyword,
    axnName: name,
    axnNameI18n: keyword,
    i18nLabels: [],
    axnIcon: "",
    vardefs,
    scriptLang: 0,
    axnVersion: 1,
    axnActivated: true,
    axnRunningPlan: 0,
    axnAsync: false,
    axnRunningConds: ["return true;"],
    axnScript: [script],
    axnViewDetails: [{axnViewName: "", axnViewKeyword: ""}],
    scriptTalk: [],
    actionTypeOODA: "",
    axnDesc: desc,
    access: 1
  };
}

const actions = [
  action(
    "action_px4_ctbr_takeoff",
    "px4ctbr_takeoff",
    "PX4 CTBR Takeoff",
    [],
    "dyn_set_mode(Agent, \"PX4CTBR\", 0, true);",
    "Use dynSettings.takeoff_* to generate the actual CTBR command."
  ),
  action(
    "action_px4_ctbr_land",
    "px4ctbr_land",
    "PX4 CTBR Land",
    [],
    "dyn_set_mode(Agent, \"PX4CTBR\", 1, true);",
    "Use dynSettings.landing_* to generate the actual CTBR command."
  ),
  action(
    "action_px4_ctbr_hover_hold",
    "px4ctbr_hover_hold",
    "PX4 CTBR Hover Hold",
    [],
    "dyn_set_mode(Agent, \"PX4CTBR\", 2, true);",
    "Use dynSettings.hover_* and altitude gains to generate the actual CTBR command."
  ),
  action(
    "action_px4_ctbr_level_flight",
    "px4ctbr_level_flight",
    "PX4 CTBR Level Flight",
    [],
    "dyn_set_mode(Agent, \"PX4CTBR\", 20, true);",
    "Use dynSettings.level_flight_* to generate the actual CTBR command."
  ),
  action(
    "action_px4_ctbr_attitude_hold",
    "px4ctbr_attitude_hold",
    "PX4 CTBR Attitude Hold",
    [],
    "dyn_set_mode(Agent, \"PX4CTBR\", 30, true);",
    "Use dynSettings.attitude_hold_* to generate the actual CTBR command."
  ),
  action(
    "action_px4_ctbr_manual",
    "px4ctbr_manual_ctbr",
    "PX4 CTBR Manual",
    [
      numberVar("thrust", "normalized thrust", 0.49),
      numberVar("roll_rate", "roll rate rad/s", 0.0),
      numberVar("pitch_rate", "pitch rate rad/s", 0.0),
      numberVar("yaw_rate", "yaw rate rad/s", 0.0)
    ],
    "dyn_set_mode(Agent, \"PX4CTBR\", 60, Numbers([thrust, roll_rate, pitch_rate, yaw_rate]), true);",
    "Manual PX4 CTBR command: thrust in [0,1], body rates in rad/s."
  ),
  action(
    "action_px4_ctbr_idle",
    "px4ctbr_idle",
    "PX4 CTBR Idle",
    [],
    "dyn_set_mode(Agent, \"PX4CTBR\", 999, true);",
    "Clear the active PX4 CTBR command."
  )
];

const modeSettings = [
  {
    modeIndex: 0,
    modeName: "Takeoff",
    modeNameI18n: "Takeoff",
    modeKeyword: "Takeoff",
    modeParamType: "ControlConfig"
  },
  {
    modeIndex: 1,
    modeName: "Land",
    modeNameI18n: "Land",
    modeKeyword: "Land",
    modeParamType: "ControlConfig"
  },
  {
    modeIndex: 2,
    modeName: "HoverHold",
    modeNameI18n: "Hover Hold",
    modeKeyword: "HoverHold",
    modeParamType: "ControlConfig"
  },
  {
    modeIndex: 20,
    modeName: "LevelFlight",
    modeNameI18n: "Level Flight",
    modeKeyword: "LevelFlight",
    modeParamType: "ControlConfig"
  },
  {
    modeIndex: 30,
    modeName: "AttitudeHold",
    modeNameI18n: "Attitude Hold",
    modeKeyword: "AttitudeHold",
    modeParamType: "ControlConfig"
  },
  {
    modeIndex: 60,
    modeName: "ManualPx4Ctbr",
    modeNameI18n: "PX4 manual CTBR",
    modeKeyword: "ManualPx4Ctbr",
    modeParamType: "DoubleVector"
  },
  {
    modeIndex: 999,
    modeName: "Idle",
    modeNameI18n: "Idle",
    modeKeyword: "Idle",
    modeParamType: ""
  }
];

const px4DynSettings = {
  vehicle_type: "multicopter",
  mass_kg: 1.5,
  gravity_mps2: 9.80665,
  max_thrust_n: 30.0,
  hover_thrust_norm: 0.5,
  max_roll_rate_radps: 3.141592653589793,
  max_pitch_rate_radps: 3.141592653589793,
  max_yaw_rate_radps: 3.141592653589793,
  linear_drag_n_per_mps: 0.05,
  quadratic_drag_n_per_mps2: 0.02,
  fixed_wing_lift_enabled: true,
  lift_coefficient: 0.8,
  fixed_wing_lift_slope_per_rad: 4.5,
  fixed_wing_zero_lift_aoa_deg: 0.0,
  fixed_wing_stall_aoa_deg: 15.0,
  fixed_wing_min_lift_coefficient: -0.4,
  fixed_wing_min_lift_speed_mps: 3.0,
  fixed_wing_default_initial_speed_mps: 24.0,
  fixed_wing_display_azimuth_offset_deg: 0.0,
  wing_area_m2: 0.5,
  air_density_kgpm3: 1.225,
  fixed_wing_aero: {
    enabled: true,
    wing_area_m2: 0.5,
    air_density_kgpm3: 1.225,
    alpha_pre_stall_deg: 20.0,
    alpha_crit_deg: 28.0,
    alpha_recover_deg: 14.0,
    beta_spin_deg: 45.0,
    cl_alpha: 4.5,
    cl_max: 1.15,
    cl_deep_stall: 0.55,
    cd0: 0.04,
    cd_alpha2: 0.28,
    cd_stall: 0.45,
    cm_stall_nose_down: -0.12,
    control_authority_min: 0.45,
    pitch_pre_stall_deg: 70.0,
    pitch_stall_deg: 88.0,
    bank_pre_stall_deg: 75.0,
    bank_stall_deg: 88.0
  },
  fixed_wing_envelope: {
    envelope_risk_pre_stall: 0.86,
    envelope_risk_stall: 0.97,
    load_pre_stall_g: 3.5,
    load_stall_g: 5.5,
    load_recover_g: 2.4,
    load_stall_margin_g: 5.0,
    pre_stall_dwell_s: 0.8,
    stall_dwell_s: 1.2,
    deep_stall_dwell_s: 2.0,
    spin_dwell_s: 2.0,
    recovery_dwell_s: 0.45,
    deterministic_disturbance_seed: 0
  },
  crash_model: {
    safe_landing_down_speed_mps: 2.0,
    hard_landing_down_speed_mps: 5.0,
    destroyed_down_speed_mps: 12.0,
    destroyed_horizontal_speed_mps: 35.0,
    safe_tilt_deg: 45.0,
    rollover_tilt_deg: 55.0,
    horizontal_speed_weight: 0.25,
    impact_hard_landing_speed_mps: 8.0,
    impact_damage_speed_mps: 16.0,
    impact_destroyed_speed_mps: 32.0,
    impact_vertical_destroyed_speed_mps: 18.0,
    impact_attitude_destroyed_tilt_deg: 45.0
  },
  loss_control_model: {
    dynamic_speed_enabled: true,
    min_drag_factor: 0.02,
    stall_drag_factor: 0.25,
    spin_drag_factor: 0.12,
    deep_stall_drag_factor: 0.18,
    gravity_factor: 1.6,
    stall_descent_speed_min_mps: 5.0,
    stall_descent_speed_max_mps: 15.0,
    deep_stall_descent_speed_min_mps: 10.0,
    deep_stall_descent_speed_max_mps: 25.0,
    spin_descent_speed_min_mps: 15.0,
    spin_descent_speed_max_mps: 35.0,
    severe_dive_descent_speed_min_mps: 30.0,
    descent_response: 3.0,
    descent_overspeed_damping: 0.1
  },
  crash_on_ground_contact: true,
  ground_contact_use_elevation_service: true,
  ground_contact_default_elevation_m: 0.0,
  ground_contact_margin_m: 0.0,
  ground_contact_elevation_timeout_ms: 80,
  ground_contact_elevation_query_interval_s: 1.0,
  ground_contact_crash_down_speed_mps: 5.0,
  ground_contact_crash_horizontal_speed_mps: 50.0,
  ground_contact_safe_tilt_deg: 45.0,
  wind_enabled: true,
  wind_use_weather_service: true,
  wind_default_speed_mps: 0.0,
  wind_default_direction_deg: 0.0,
  wind_query_timeout_ms: 80,
  wind_query_interval_s: 1.0,
  wind_drift_gain: 1.0,
  wind_drift_resistance_scale: false,
  wind_loss_of_control_enabled: true,
  wind_resistance_mps: 10.0,
  fixed_wing_wind_stall_enabled: true,
  fixed_wing_wind_stall_roll_deg: 20.0,
  fixed_wing_wind_stall_pitch_deg: -10.0,
  fixed_wing_wind_stall_glide_speed_mps: 8.0,
  fixed_wing_wind_stall_sink_rate_mps: 3.0,
  physics_substep_dt_max: 0.02,
  physics_substep_count_max: 64,
  high_speed_physics_substep_count_max: 4,
  high_speed_dynamics_dt_max_s: 0.1,
  max_runtime_dt: 60.0,
  clamp_input: true,
  diagnostic_log_enabled: false,
  diagnostic_log_interval_s: 1.0,
  waypoint_guidance_enabled: true,
  waypoint_guidance: {
    enabled: true,
    loop_waypoints: false,
    land_at_end: false,
    takeoff_alt_m: 80.0,
    acceptance_radius_m: 35.0,
    acceptance_altitude_m: 8.0,
    flythrough_radius_scale: 3.0,
    flythrough_away_scale: 1.1,
    flythrough_away_bias_m: 5.0,
    landing_approach_dist_m: 500.0,
    landing_target_alt_m: 0.5,
    landing_complete_alt_m: 2.0,
    orbit_altitude_floor_m: 80.0,
    orbit_radius_m: 350.0,
    orbit_min_radius_m: 200.0,
    orbit_max_radius_m: 500.0,
    orbit_capture_enabled: true,
    orbit_capture_entry_waypoint_enabled: false,
    orbit_capture_radius_ratio: 1.0,
    orbit_capture_entry_radius_scale: 1.0,
    orbit_capture_trigger_radius_scale: 1.6,
    orbit_capture_acceptance_m: 60.0,
    orbit_capture_radius_tolerance_scale: 0.25,
    orbit_capture_heading_acceptance_deg: 60.0,
    orbit_entry_ramp_time_s: 10.0,
    orbit_tangent_offset_deg: 90.0,
    orbit_heading_gain_scale: 0.5,
    orbit_radius_bank_deg: 3.0,
    orbit_radius_heading_gain_deg_per_m: 0.08,
    orbit_radius_heading_limit_deg: 45.0,
    orbit_radius_bank_gain_deg_per_m: 0.02,
    orbit_radius_bank_limit_deg: 12.0,
    orbit_max_bank_deg: 12.0,
    orbit_pitch_limit_deg: 6.0,
    orbit_yaw_rate_limit_scale: 1.25,
    orbit_yaw_rate_command_scale: 1.0,
    orbit_capture_yaw_rate_command_scale: 0.25,
    orbit_beta_damping_gain: 0.45,
    roll_heading_gain: 0.8,
    max_bank_deg: 35.0,
    pitch_altitude_gain: 0.3,
    max_pitch_deg: 15.0,
    attitude_gain: 3.0,
    yaw_gain: 1.5,
    fixed_wing_coordinated_turn_enabled: true,
    fixed_wing_coordinated_turn_gain: 1.0,
    fixed_wing_coordinated_turn_min_speed_mps: 12.0,
    fixed_wing_direct_yaw_rate_enabled: false,
    fixed_wing_yaw_rate_scale: 0.4,
    fixed_wing_min_waypoint_spacing_m: 600.0,
    fixed_wing_start_from_first_waypoint: true,
    fixed_wing_wait_for_waypoints_before_default_speed: true,
    cruise_airspeed_mps: 25.0,
    cruise_thrust_norm: 0.55,
    speed_thrust_gain: 0.02,
    min_fixed_wing_thrust_norm: 0.3,
    min_thrust_norm: 0.15,
    max_thrust_norm: 0.8,
    multicopter_max_speed_mps: 15.0,
    multicopter_position_gain: 0.45,
    multicopter_velocity_gain: 0.35,
    max_roll_rate_radps: 2.0,
    max_pitch_rate_radps: 1.5,
    max_yaw_rate_radps: 1.5,
    rate_limiter_enabled: true,
    rate_limiter_thrust_per_s: 0.5,
    rate_limiter_rate_radps2: 4.0,
    rate_limiter_dt_max_s: 0.5,
    control_substep_dt_max_s: 0.2,
    control_substep_count_max: 16,
    high_speed_control_substep_count_max: 8,
    sim_speed_multiplier: 1.0
  },
  takeoff_target_alt_m: 80.0,
  takeoff_thrust_norm: 0.58,
  takeoff_min_thrust_norm: 0.52,
  landing_target_alt_m: 0.0,
  landing_thrust_norm: 0.42,
  hover_target_alt_m: 80.0,
  level_flight_target_alt_m: 80.0,
  level_flight_roll_deg: 0.0,
  level_flight_pitch_deg: 8.0,
  level_flight_yaw_rate_radps: 0.0,
  level_flight_thrust_norm: 0.52,
  attitude_hold_roll_deg: 0.0,
  attitude_hold_pitch_deg: 0.0,
  attitude_hold_yaw_rate_radps: 0.0,
  attitude_hold_thrust_norm: 0.49,
  zero_thrust_glide_disabled: true,
  zero_thrust_glide_enabled: true,
  zero_thrust_glide_thrust_norm_threshold: 0.001,
  zero_thrust_glide_roll_deg: 0.0,
  zero_thrust_glide_pitch_deg: -3.0,
  zero_thrust_recovery_glide_speed_mps: 10.0,
  zero_thrust_recovery_glide_sink_rate_mps: 1.0,
  altitude_hold_gain: 0.018,
  vertical_speed_damping: 0.035,
  attitude_hold_rate_gain: 1.8,
  min_control_thrust_norm: 0.0,
  max_control_thrust_norm: 0.8,
  modeSettings
};

const px4PluginDefaultSettings = {
  freqdistPlugin: null,
  freqdistPluginSettings: null,
  dynSettings: px4DynSettings,
  evidences: null,
  prejudgmentModels: null,
  paramsfilter: null
};

const px4DynSettingRecord = {
  pluginName: "iagnt_dynamics_px4_ctbr",
  pluginNote: "PX4 CTBR 6DOF",
  pluginNoteI18n: "PX4 CTBR 六自由度动力学",
  pluginSignature: "dynamics_px4_ctbr_6dof_S4bV2zQp9nK1",
  pluginDefaultSettings: JSON.stringify(px4PluginDefaultSettings)
};

const px4Dynamics = [
  {
    dynAsDefault: true,
    dynKeyword: "PX4CTBR",
    dynPluginName: "iagnt_dynamics_px4_ctbr",
    dynSettings: px4DynSettingRecord
  }
];

const waypointPack = {
  wpsKey: "PX4_CTBR_TEST_ROUTE",
  wpsUsage: "test",
  wpsKeyword: "waypoint_guidance_route0",
  wpsFrame: 0,
  wps: [
    {
      wpsCore: [120.29028593485106, 23.271775093915934, 0, 1, 0],
      useExt: 1,
      speed: 0,
      roll: 0,
      pitch: 0,
      yaw: 0,
      yawEx: 0,
      hold_s: 0
    },
    {
      wpsCore: [120.29105000000000, 23.272340000000000, 90, 1, 35],
      useExt: 1,
      speed: 12,
      roll: 0,
      pitch: 0,
      yaw: 35,
      yawEx: 35,
      hold_s: 3
    },
    {
      wpsCore: [120.29228000000000, 23.271720000000000, 110, 1, 110],
      useExt: 1,
      speed: 14,
      roll: 0,
      pitch: 0,
      yaw: 110,
      yawEx: 110,
      hold_s: 0
    },
    {
      wpsCore: [120.29178000000000, 23.270620000000000, 95, 1, 190],
      useExt: 1,
      speed: 13,
      roll: 0,
      pitch: 0,
      yaw: 190,
      yawEx: 190,
      hold_s: 0
    },
    {
      wpsCore: [120.29024000000000, 23.270420000000000, 85, 1, 265],
      useExt: 1,
      speed: 10,
      roll: 0,
      pitch: 0,
      yaw: 265,
      yawEx: 265,
      hold_s: 5
    },
    {
      wpsCore: [120.28956000000000, 23.271420000000000, 80, 1, 330],
      useExt: 1,
      speed: 12,
      roll: 0,
      pitch: 0,
      yaw: 330,
      yawEx: 330,
      hold_s: 0
    }
  ],
  wpsGenPOIs: [],
  wpsPathPlanner: "",
  wpsGenFences: [],
  wpsGenTimeConsumed: 0,
  wpsTalk: []
};

const commonAgentFields = {
  agentDesc: "PX4 CTBR waypoint-guided six-degree-of-freedom dynamics test agent.",
  entitySignature: "",
  agentName: "PX4 CTBR Quadrotor Test",
  agentNameI18n: "PX4 CTBR Quadrotor Test",
  agentPath: "PX4CTBRTest/PX4CTBRTest.json",
  i18nLabels: [],
  agentKeyword: "PX4CTBRTest",
  agentUsageLabel: ["test", "px4", "ctbr"],
  modelUrlSlim: "",
  modelUrlFat: "",
  modelUrlMedium: "",
  modelUrlPAK: "",
  modelUrlSymbols: [],
  modelAbstracted: [],
  clusterComms: {},
  subagents: [],
  freelanceable: false,
  freelanceableDynamics: [],
  locatable: false,
  locatableDynamics: [],
  navigatable: false,
  navigatableDynamics: [],
  missionable: true,
  missionableDynamics: px4Dynamics,
  operatable: true,
  useIb: false,
  cognitiveConfig: {},
  stopCond: {stopCondType: 0, vicinityDist: 0},
  agentType: "Instagent",
  smdComponentKey: [],
  fldmds: [],
  waypoints: [waypointPack],
  pois: [],
  fences: [],
  vardefs: [],
  varpool: [],
  axns: actions,
  tsmarks: [],
  agentJetdsCodes: [],
  oodas: [],
  bts: [],
  commStackConfig: {},
  agentCamp: "BLUE",
  agentCampName: "Blue",
  doctrines: [],
  ncycles: 1,
  evalIndexes: [],
  audit,
  isDelete: false,
  order: Date.now(),
  agentTag: 0,
  useCount: 0,
  businessType: "5"
};

db.Agent.replaceOne(
  {_id: agentKey},
  {
    _id: agentKey,
    ...commonAgentFields,
    _class: "com.gaea.agent.pojo.Agent"
  },
  {upsert: true}
);

db.AgentInstance.replaceOne(
  {_id: agentId},
  {
    _id: agentId,
    agentKey,
    agentDesc: commonAgentFields.agentDesc,
    waypoints: [waypointPack],
    modelUrlSymbols: [],
    instanceName,
    asmParentPath: agentId,
    agentInstId: "",
    agentOffsetKey: "",
    agentKeyword: "PX4CTBRTest",
    asmKey: "",
    agentName: "PX4 CTBR Quadrotor Test",
    agentCamp: "BLUE",
    agentNameI18n: "PX4 CTBR Quadrotor Test",
    agentType: "Instagent",
    modelUrlSlim: "",
    modelUrlFat: "",
    modelUrlPAK: "",
    modelUrlMedium: "",
    doctrines: [],
    iffcode: blueIff,
    clusterCodes: ["g#000000000"],
    ncycles: 1,
    agentJetdsCodes: [],
    instanceNodeType: 0,
    freelanceable: false,
    freelanceableDynamics: [],
    locatable: false,
    locatableDynamics: [],
    navigatable: false,
    navigatableDynamics: [],
    missionable: true,
    missionableDynamics: px4Dynamics,
    vardefs: [],
    varpool: [],
    audit,
    _class: "com.gaea.agentinst.pojo.AgentInstance"
  },
  {upsert: true}
);

const patternAgent = {
  agentKey,
  agentId,
  instanceName,
  agentInstId: "",
  agentEntityId: "",
  agentLabel: "PX4CTBR_TEST",
  agentNote: "PX4 CTBR waypoint-guided route test entity.",
  agentIcon: "",
  asmParentPath: agentId,
  azimuth: 0,
  speed0: 0,
  iffcode: blueIff,
  clusterCodes: ["g#000000000"],
  waypointsIndexActive: 0,
  waypoints: [waypointPack],
  ncycles: 1,
  freelanceable: false,
  freelanceableDynamics: [],
  locatable: false,
  locatableDynamics: [],
  navigatable: false,
  navigatableDynamics: [],
  missionable: true,
  missionableDynamics: px4Dynamics,
  order: Date.now()
};

db.AgentRunningPattern.replaceOne(
  {_id: patternSig},
  {
    _id: patternSig,
    patternName: "PX4 CTBR Waypoint Guidance Test Pattern",
    patternNameI18n: "PX4 CTBR Waypoint Guidance Test Pattern",
    patternNote: "Single PX4 CTBR entity following a multi-leg route through internal waypoint guidance. Helper actions remain available for manual override.",
    patternAgents: [patternAgent],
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
    simulationNote: "Standalone local scenario for PX4 CTBR dynamics validation.",
    simulationNoteI18n: "",
    runningPatterns: [
      {
        patternSigRef: patternSig,
        patternAgentUpdates: [
          {
            patternAgentInstId: agentId,
            patternAgentInstWaypoints: null,
            patternAgentAzimuth: 0
          }
        ]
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
    {_id: `ts_px4_ctbr_test_manual_${tenantId}`},
    {
      _id: `ts_px4_ctbr_test_manual_${tenantId}`,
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
    background: "Local PX4 CTBR dynamics smoke scenario.",
    purpose: "Verify that LaViC can load a PX4 CTBR six-degree-of-freedom test entity.",
    samplingMethod: "田口方法",
    factorDesign: "均匀设计",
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
  agentId,
  doeConfigSig,
  doeResultSig,
  tenantIds
});
MONGO_JS
