use std::{
    collections::{BTreeMap, BTreeSet},
    sync::{Arc, RwLock},
};

use gaeactor_core::{
    AgentRuntimeState, EngineStatus, EvaluationResult, ExperimentCommand, FormationSnapshot,
    HandleAgentAssignment, LogDirInfo, ReviewControlCommand, ReviewLoadCommand, ReviewSummary,
    RuntimePatternCommand, RuntimeTimelineCommand,
};
use gaeactor_dynamics::DynamicsHost;
use gaeactor_entity::EntityCatalog;
use gaeactor_event::EventBatch;
use gaeactor_model_sdk::AgentPluginSet;
use gaeactor_replay::{ReplayRecorder, ReviewSession};
use gaeactor_scene::{SceneDefinition, UnitPolicy};
use gaeactor_transmit::SharedTransmissionBus;
use serde_json::Value;
use tokio::task::JoinHandle;

use crate::action_template::ActionTemplate;
use crate::communication::CommunicationIndex;
use crate::script_compat::{OodaScriptTemplate, ScriptInventory};
use crate::spatial::SpatialIndex;

#[derive(Debug, Clone, Default)]
pub(crate) struct AgentTransControlState {
    pub(crate) transswitch: bool,
    pub(crate) selected_target_id: Option<String>,
}

#[derive(Debug, Clone, Default)]
pub(crate) struct AgentDtControlState {
    pub(crate) dt: f64,
    pub(crate) ncycles: i32,
}

#[derive(Debug)]
pub(crate) struct SimulationState {
    pub(crate) status: EngineStatus,
    pub(crate) last_experiment: Option<ExperimentCommand>,
    pub(crate) last_process_ctrlparam: Option<String>,
    pub(crate) active_sim_id: Option<String>,
    pub(crate) review_list: Vec<ReviewSummary>,
    pub(crate) last_review: Option<ReviewLoadCommand>,
    pub(crate) last_review_control: Option<ReviewControlCommand>,
    pub(crate) last_runtime_pattern: Option<RuntimePatternCommand>,
    pub(crate) runtime_pattern_catalog: BTreeMap<String, RuntimePatternCommand>,
    pub(crate) runtime_patterns: BTreeMap<String, AgentRuntimeState>,
    pub(crate) evaluation_result: EvaluationResult,
    pub(crate) log_dir: LogDirInfo,
    pub(crate) entity_catalog: EntityCatalog,
    pub(crate) runtime_entity_catalog: EntityCatalog,
    pub(crate) timeline_catalog: BTreeMap<String, RuntimeTimelineCommand>,
    pub(crate) design_plugin_catalog: BTreeMap<String, AgentPluginSet>,
    pub(crate) runtime_plugin_catalog: BTreeMap<String, AgentPluginSet>,
    pub(crate) design_action_catalog: BTreeMap<String, BTreeMap<String, ActionTemplate>>,
    pub(crate) runtime_action_catalog: BTreeMap<String, BTreeMap<String, ActionTemplate>>,
    pub(crate) script_inventory: ScriptInventory,
    pub(crate) design_ooda_catalog: BTreeMap<String, Vec<OodaScriptTemplate>>,
    pub(crate) runtime_ooda_catalog: BTreeMap<String, Vec<OodaScriptTemplate>>,
    pub(crate) smd_effects: BTreeSet<SmdEffectState>,
    pub(crate) engagement_states: BTreeMap<String, EngagementState>,
    pub(crate) link_effects: BTreeSet<LinkEffectState>,
    pub(crate) launched_entities: BTreeSet<String>,
    pub(crate) runtime_plugin_states: BTreeMap<String, BTreeMap<String, Value>>,
    pub(crate) dynamics_host: DynamicsHost,
    pub(crate) event_log: EventBatch,
    pub(crate) transmission_bus: SharedTransmissionBus,
    pub(crate) replay_recorder: ReplayRecorder,
    pub(crate) review_session: ReviewSession,
    pub(crate) scene_definition: Option<SceneDefinition>,
    pub(crate) unit_policy: Option<UnitPolicy>,
    pub(crate) last_experiment_config: Option<Value>,
    pub(crate) last_doctrine_launch_events: Vec<Value>,
    pub(crate) doctrine_catalog: Vec<Value>,
    pub(crate) experiment_data: Option<Value>,
    pub(crate) runtime_speed: f64,
    pub(crate) review_speed: f64,
    pub(crate) tick_interval_ms: u64,
    pub(crate) tick_handle: Option<JoinHandle<()>>,
    pub(crate) cycle_count: u64,
    pub(crate) record_enabled: bool,
    pub(crate) handle_agent_assignments: BTreeMap<String, HandleAgentAssignment>,
    pub(crate) formation_catalog: BTreeMap<String, FormationSnapshot>,
    pub(crate) agent_trans_controls: BTreeMap<String, AgentTransControlState>,
    pub(crate) agent_dt_controls: BTreeMap<String, AgentDtControlState>,
    pub(crate) script_version_code: i32,
    pub(crate) script_store: BTreeMap<String, BTreeMap<String, String>>,
    pub(crate) script_debug_enabled: bool,
    pub(crate) script_debug_agent_id: Option<String>,
    pub(crate) spatial_index: SpatialIndex,
    pub(crate) communication_index: CommunicationIndex,
    pub(crate) weather_count: usize,
    pub(crate) building_count: usize,
    pub(crate) doctrine_count: usize,
    pub(crate) formation_count: usize,
}

#[derive(Debug, Clone, Default, PartialEq, Eq, PartialOrd, Ord)]
pub(crate) struct SmdEffectState {
    pub(crate) owner_agent_id: String,
    pub(crate) observed_entity_id: String,
    pub(crate) sensor_id: String,
    pub(crate) script_id: Option<String>,
    pub(crate) effect_kind: String,
}

#[derive(Debug, Clone, Default)]
pub(crate) struct EngagementState {
    pub(crate) controller_agent_id: String,
    pub(crate) effector_agent_id: String,
    pub(crate) target_agent_id: String,
    pub(crate) completed: bool,
    pub(crate) failed: bool,
}

#[derive(Debug, Clone, Default, PartialEq, Eq, PartialOrd, Ord)]
pub(crate) struct LinkEffectState {
    pub(crate) source_agent_id: String,
    pub(crate) relay_agent_id: String,
    pub(crate) target_agent_id: String,
    pub(crate) effect_kind: String,
}

impl Default for SimulationState {
    fn default() -> Self {
        Self {
            status: EngineStatus::Ready,
            last_experiment: None,
            last_process_ctrlparam: None,
            active_sim_id: None,
            review_list: Vec::new(),
            last_review: None,
            last_review_control: None,
            last_runtime_pattern: None,
            runtime_pattern_catalog: BTreeMap::new(),
            runtime_patterns: BTreeMap::new(),
            evaluation_result: EvaluationResult::default(),
            log_dir: LogDirInfo::default(),
            entity_catalog: EntityCatalog::default(),
            runtime_entity_catalog: EntityCatalog::default(),
            timeline_catalog: BTreeMap::new(),
            design_plugin_catalog: BTreeMap::new(),
            runtime_plugin_catalog: BTreeMap::new(),
            design_action_catalog: BTreeMap::new(),
            runtime_action_catalog: BTreeMap::new(),
            script_inventory: ScriptInventory::default(),
            design_ooda_catalog: BTreeMap::new(),
            runtime_ooda_catalog: BTreeMap::new(),
            smd_effects: BTreeSet::new(),
            engagement_states: BTreeMap::new(),
            link_effects: BTreeSet::new(),
            launched_entities: BTreeSet::new(),
            runtime_plugin_states: BTreeMap::new(),
            dynamics_host: DynamicsHost::new(),
            event_log: EventBatch::default(),
            transmission_bus: SharedTransmissionBus::default(),
            replay_recorder: ReplayRecorder::default(),
            review_session: ReviewSession::default(),
            scene_definition: None,
            unit_policy: None,
            last_experiment_config: None,
            last_doctrine_launch_events: Vec::new(),
            doctrine_catalog: Vec::new(),
            experiment_data: None,
            runtime_speed: 1.0,
            review_speed: 1.0,
            tick_interval_ms: 100,
            tick_handle: None,
            cycle_count: 0,
            record_enabled: false,
            handle_agent_assignments: BTreeMap::new(),
            formation_catalog: BTreeMap::new(),
            agent_trans_controls: BTreeMap::new(),
            agent_dt_controls: BTreeMap::new(),
            script_version_code: 1,
            script_store: BTreeMap::new(),
            script_debug_enabled: false,
            script_debug_agent_id: None,
            spatial_index: SpatialIndex::default(),
            communication_index: CommunicationIndex::default(),
            weather_count: 0,
            building_count: 0,
            doctrine_count: 0,
            formation_count: 0,
        }
    }
}

#[derive(Clone)]
pub struct SharedSimulationRuntime {
    pub(crate) inner: Arc<RwLock<SimulationState>>,
}

impl Default for SharedSimulationRuntime {
    fn default() -> Self {
        Self {
            inner: Arc::new(RwLock::new(SimulationState::default())),
        }
    }
}

impl SharedSimulationRuntime {
    pub fn new() -> Self {
        Self::default()
    }
}
