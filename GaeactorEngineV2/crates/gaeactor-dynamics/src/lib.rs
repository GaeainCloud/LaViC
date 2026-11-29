mod common;
mod plugins;

use std::{collections::BTreeMap, sync::Arc};

use gaeactor_model_sdk::{
    AgentPluginSet, ModelPlugin, PluginCommand, PluginDescriptor, PluginError,
    PluginExecutionContext, PluginKind, PluginRegistry, binding_storage_key,
};
use serde::{Deserialize, Serialize};
use serde_json::Value;

pub use common::EntityKinematics;
use plugins::builtin_generic_dynamics_plugins;
pub use plugins::{
    DirectSensorClusterPlugin, FreeSpaceP2pPropagatorPlugin, FreeSpaceRadarPropagatorPlugin,
    GeneralMainPathFollowerPlugin, GenericPropagatorPlugin, ModeDispatchSchedulerPlugin,
    PassthroughVarDecoratorPlugin, PayloadSensorClusterPlugin, RouteFollowingPlannerPlugin,
    ShipSimplePlugin, SimpleDetectionSensorClusterPlugin, SimpleKinematicsPlugin, UavCtbrPlugin,
};

pub type Waypoint = Value;

#[derive(Debug, Clone, Serialize, Deserialize, Default)]
pub struct PluginExecutionEnvelope {
    pub binding_key: String,
    pub plugin_name: String,
    pub plugin_kind: PluginKind,
    pub state: Value,
    #[serde(default)]
    pub emitted_events: Vec<Value>,
    #[serde(default)]
    pub diagnostics: Vec<String>,
}

#[derive(Clone, Debug)]
pub struct DynamicsHost {
    registry: PluginRegistry,
}

impl Default for DynamicsHost {
    fn default() -> Self {
        Self::new()
    }
}

impl DynamicsHost {
    pub fn new() -> Self {
        Self::with_builtin_plugins().expect("builtin plugins should register")
    }

    pub fn with_builtin_plugins() -> Result<Self, PluginError> {
        let mut host = Self {
            registry: PluginRegistry::new(),
        };
        host.register(Arc::new(SimpleKinematicsPlugin))?;
        host.register(Arc::new(ShipSimplePlugin))?;
        host.register(Arc::new(UavCtbrPlugin))?;
        host.register(Arc::new(GeneralMainPathFollowerPlugin))?;
        for plugin in builtin_generic_dynamics_plugins() {
            host.register(plugin)?;
        }
        host.register(Arc::new(RouteFollowingPlannerPlugin))?;
        host.register(Arc::new(ModeDispatchSchedulerPlugin))?;
        host.register(Arc::new(PassthroughVarDecoratorPlugin))?;
        host.register(Arc::new(GenericPropagatorPlugin))?;
        host.register(Arc::new(FreeSpaceP2pPropagatorPlugin))?;
        host.register(Arc::new(FreeSpaceRadarPropagatorPlugin))?;
        host.register(Arc::new(PayloadSensorClusterPlugin))?;
        host.register(Arc::new(DirectSensorClusterPlugin))?;
        host.register(Arc::new(SimpleDetectionSensorClusterPlugin))?;
        Ok(host)
    }

    pub fn register(&mut self, plugin: Arc<dyn ModelPlugin>) -> Result<(), PluginError> {
        self.registry.register(plugin)
    }

    pub fn descriptors(&self) -> Vec<PluginDescriptor> {
        self.registry.descriptors()
    }

    pub fn descriptors_by_kind(&self, kind: PluginKind) -> Vec<PluginDescriptor> {
        self.registry.descriptors_by_kind(kind)
    }

    pub fn initialize_bindings(
        &self,
        bindings: &AgentPluginSet,
    ) -> Result<BTreeMap<String, Value>, PluginError> {
        let mut states = BTreeMap::new();
        for (index, binding) in bindings.bindings.iter().enumerate() {
            states.insert(
                binding_storage_key(binding, index),
                self.registry.initialize_state(binding)?,
            );
        }
        Ok(states)
    }

    pub fn execute_default_cycle(
        &self,
        bindings: &AgentPluginSet,
        states: &BTreeMap<String, Value>,
        context: &PluginExecutionContext,
        command: Option<&PluginCommand>,
    ) -> Result<Vec<PluginExecutionEnvelope>, PluginError> {
        let binding_indexes = bindings
            .default_binding_entries()
            .into_iter()
            .map(|(index, _)| index)
            .collect::<Vec<_>>();

        self.execute_binding_indexes(bindings, &binding_indexes, states, context, command)
    }

    pub fn execute_binding_indexes(
        &self,
        bindings: &AgentPluginSet,
        binding_indexes: &[usize],
        states: &BTreeMap<String, Value>,
        context: &PluginExecutionContext,
        command: Option<&PluginCommand>,
    ) -> Result<Vec<PluginExecutionEnvelope>, PluginError> {
        let mut results = Vec::new();

        for index in binding_indexes {
            let Some(binding) = bindings.bindings.get(*index) else {
                continue;
            };
            let binding_key = binding_storage_key(binding, *index);
            let state = states.get(&binding_key).cloned().unwrap_or(Value::Null);
            let result = self.registry.execute(binding, context, &state, command)?;
            results.push(PluginExecutionEnvelope {
                binding_key,
                plugin_name: binding.plugin_name.clone(),
                plugin_kind: binding.plugin_kind,
                state: result.state,
                emitted_events: result.emitted_events,
                diagnostics: result.diagnostics,
            });
        }

        Ok(results)
    }

    pub fn update_waypoints(
        &self,
        bindings: &AgentPluginSet,
        states: &mut BTreeMap<String, Value>,
        entity_id: &str,
        waypoints: &[Waypoint],
    ) {
        let route = Value::Array(waypoints.to_vec());

        for (index, binding) in bindings.bindings.iter().enumerate() {
            if binding.plugin_kind != PluginKind::PathPlanner {
                continue;
            }

            let binding_key = binding_storage_key(binding, index);
            let state = states.entry(binding_key).or_insert_with(|| {
                serde_json::json!({
                    "activeWaypointIndex": 0,
                    "route": [],
                    "entityId": entity_id,
                })
            });
            state["entityId"] = serde_json::json!(entity_id);
            state["route"] = route.clone();
            state["activeWaypointIndex"] = serde_json::json!(0);
        }
    }
}

#[cfg(test)]
mod tests {
    use gaeactor_model_sdk::{PluginBinding, PluginModeDescriptor};
    use serde_json::json;

    use super::*;

    #[test]
    fn builtins_register_expected_plugin_categories() {
        let host = DynamicsHost::new();

        assert!(
            host.descriptors_by_kind(PluginKind::Dynamics)
                .iter()
                .any(|descriptor| descriptor.id == "iagnt_dynamics_ship_simple")
        );
        assert!(
            host.descriptors_by_kind(PluginKind::Dynamics)
                .iter()
                .any(|descriptor| descriptor.id == "iagnt_dynamics_missile_targeting")
        );
        assert!(
            host.descriptors_by_kind(PluginKind::PathPlanner)
                .iter()
                .any(|descriptor| descriptor.id == "iagnt_pathplanner_route_following")
        );
        assert!(
            host.descriptors_by_kind(PluginKind::RuntimeScheduler)
                .iter()
                .any(|descriptor| descriptor.id == "iagnt_rscheduler_mode_dispatch")
        );
        assert!(
            host.descriptors_by_kind(PluginKind::Propagator)
                .iter()
                .any(|descriptor| descriptor.id == "propagator_fsppgtl_p2p")
        );
        assert!(
            host.descriptors_by_kind(PluginKind::SensorCluster)
                .iter()
                .any(|descriptor| descriptor.id == "sensorcluster_direct")
        );
    }

    #[test]
    fn generic_support_plugins_keep_configuration_state() {
        let host = DynamicsHost::new();
        let bindings = AgentPluginSet {
            entity_kind: "generic".to_string(),
            bindings: vec![
                PluginBinding {
                    plugin_name: "iagnt_propagator_generic".to_string(),
                    plugin_kind: PluginKind::Propagator,
                    plugin_keyword: Some("propagator-1".to_string()),
                    is_default: true,
                    settings: json!({"configuredPluginName": "legacy-propagator"}),
                    modes: Vec::new(),
                },
                PluginBinding {
                    plugin_name: "iagnt_sensorcluster_payload".to_string(),
                    plugin_kind: PluginKind::SensorCluster,
                    plugin_keyword: Some("sensor-cluster-1".to_string()),
                    is_default: true,
                    settings: json!({"sensors": [{"sensorId": "sensor-1", "radiusMeters": 1000.0}]}),
                    modes: Vec::new(),
                },
            ],
        };

        let states = host
            .initialize_bindings(&bindings)
            .expect("support plugin state should initialize");
        let results = host
            .execute_default_cycle(
                &bindings,
                &states,
                &PluginExecutionContext {
                    sim_id: Some("sim-1".to_string()),
                    entity_id: "entity-1".to_string(),
                    entity_kind: "generic".to_string(),
                    delta_seconds: 0.1,
                    timestamp_ms: 100,
                },
                None,
            )
            .expect("support plugin execution should work");

        assert_eq!(results.len(), 2);
        assert!(
            results
                .iter()
                .any(|result| result.plugin_kind == PluginKind::Propagator
                    && result.emitted_events[0]["type"] == "propagator_tick")
        );
        assert!(
            results
                .iter()
                .any(|result| result.plugin_kind == PluginKind::SensorCluster
                    && result.emitted_events[0]["type"] == "sensor_cluster_tick")
        );
    }

    #[test]
    fn host_initializes_and_executes_default_binding_cycle() {
        let host = DynamicsHost::new();
        let bindings = AgentPluginSet {
            entity_kind: "ShipSimple".to_string(),
            bindings: vec![PluginBinding {
                plugin_name: "iagnt_dynamics_ship_simple".to_string(),
                plugin_kind: PluginKind::Dynamics,
                plugin_keyword: Some("SimpleShip".to_string()),
                is_default: true,
                settings: json!({
                    "V_max": 12.0,
                    "port_speed": 8.0,
                    "port_azimuth": 90.0,
                }),
                modes: vec![PluginModeDescriptor {
                    mode_index: 0,
                    mode_name: Some("SailOut".to_string()),
                    mode_name_i18n: None,
                    mode_keyword: Some("SailOut".to_string()),
                    mode_param_type: Some("Location".to_string()),
                }],
            }],
        };

        let states = host
            .initialize_bindings(&bindings)
            .expect("initialization should work");
        let results = host
            .execute_default_cycle(
                &bindings,
                &states,
                &PluginExecutionContext {
                    sim_id: Some("sim-1".to_string()),
                    entity_id: "runtime-agent-1".to_string(),
                    entity_kind: "ShipSimple".to_string(),
                    delta_seconds: 2.0,
                    timestamp_ms: 1000,
                },
                Some(&PluginCommand {
                    mode_index: Some(20),
                    mode_keyword: Some("NewHeading".to_string()),
                    params: json!({"speed": 10.0}),
                    force: true,
                    ..PluginCommand::default()
                }),
            )
            .expect("execution should work");

        assert_eq!(results.len(), 1);
        assert_eq!(results[0].plugin_name, "iagnt_dynamics_ship_simple");
        assert!(
            results[0].state["position_meters"][1]
                .as_f64()
                .unwrap_or_default()
                > 0.0
        );
        assert_eq!(
            results[0].state["metadata"]["active_mode_keyword"],
            "NewHeading"
        );
    }

    #[test]
    fn generic_builtin_tracks_target_updates_for_missile_profile() {
        let host = DynamicsHost::new();
        let bindings = AgentPluginSet {
            entity_kind: "MissileProNav".to_string(),
            bindings: vec![PluginBinding {
                plugin_name: "iagnt_dynamics_missile_targeting".to_string(),
                plugin_kind: PluginKind::Dynamics,
                plugin_keyword: Some("MissileProNav".to_string()),
                is_default: true,
                settings: json!({
                    "missileConfigs": {
                        "max_speed": 850.0
                    }
                }),
                modes: vec![PluginModeDescriptor {
                    mode_index: 30,
                    mode_name: Some("ChangeTargetLocation".to_string()),
                    mode_name_i18n: None,
                    mode_keyword: Some("ChangeTargetLocation".to_string()),
                    mode_param_type: Some("Location".to_string()),
                }],
            }],
        };

        let states = host
            .initialize_bindings(&bindings)
            .expect("initialization should work");
        let results = host
            .execute_default_cycle(
                &bindings,
                &states,
                &PluginExecutionContext {
                    sim_id: Some("sim-1".to_string()),
                    entity_id: "missile-1".to_string(),
                    entity_kind: "MissileProNav".to_string(),
                    delta_seconds: 1.0,
                    timestamp_ms: 1000,
                },
                Some(&PluginCommand {
                    mode_index: Some(30),
                    mode_keyword: Some("ChangeTargetLocation".to_string()),
                    params: json!({
                        "target_longitude": 5200.1,
                        "target_latitude": 30.2,
                        "target_altitude": 80.0
                    }),
                    force: true,
                    ..PluginCommand::default()
                }),
            )
            .expect("execution should work");

        assert_eq!(results.len(), 1);
        assert_eq!(results[0].plugin_name, "iagnt_dynamics_missile_targeting");
        assert_eq!(
            results[0].state["metadata"]["navigation_target"]["lon"],
            5200.1
        );
        assert!(
            results[0].state["scalar_speed_mps"]
                .as_f64()
                .unwrap_or_default()
                > 0.0
        );
    }

    #[test]
    fn route_following_planner_waypoints_can_be_replaced() {
        let host = DynamicsHost::new();
        let bindings = AgentPluginSet {
            entity_kind: "ship".to_string(),
            bindings: vec![PluginBinding {
                plugin_name: "iagnt_pathplanner_route_following".to_string(),
                plugin_kind: PluginKind::PathPlanner,
                plugin_keyword: Some("waypoint-path-planner".to_string()),
                is_default: true,
                settings: json!({
                    "waypoints": [{"lon": 1.0, "lat": 2.0}]
                }),
                modes: Vec::new(),
            }],
        };
        let mut states = host
            .initialize_bindings(&bindings)
            .expect("planner state should initialize");

        host.update_waypoints(
            &bindings,
            &mut states,
            "runtime-ship-1",
            &[
                json!({"lon": 10.0, "lat": 20.0}),
                json!({"lon": 30.0, "lat": 40.0}),
            ],
        );

        let state = states
            .get("iagnt_pathplanner_route_following::waypoint-path-planner")
            .expect("planner state should exist");
        assert_eq!(state["entityId"], "runtime-ship-1");
        assert_eq!(state["route"][0]["lon"], 10.0);
        assert_eq!(state["route"][1]["lat"], 40.0);
        assert_eq!(state["activeWaypointIndex"], 0);
    }

    #[test]
    fn uav_builtin_tracks_point_flight_target_after_motion_refactor() {
        let host = DynamicsHost::new();
        let bindings = AgentPluginSet {
            entity_kind: "UAVCTBR".to_string(),
            bindings: vec![PluginBinding {
                plugin_name: "iagnt_dynamics_uav_ctbr".to_string(),
                plugin_kind: PluginKind::Dynamics,
                plugin_keyword: Some("UAVCTBR".to_string()),
                is_default: true,
                settings: json!({
                    "cruise_speed": 15.0,
                    "max_forward_speed": 22.0,
                    "max_climb_rate": 5.0,
                }),
                modes: vec![PluginModeDescriptor {
                    mode_index: 20,
                    mode_name: Some("PointFlight".to_string()),
                    mode_name_i18n: None,
                    mode_keyword: Some("PointFlight".to_string()),
                    mode_param_type: Some("DoubleVector".to_string()),
                }],
            }],
        };

        let states = host
            .initialize_bindings(&bindings)
            .expect("initialization should work");
        let results = host
            .execute_default_cycle(
                &bindings,
                &states,
                &PluginExecutionContext {
                    sim_id: Some("sim-1".to_string()),
                    entity_id: "runtime-uav-1".to_string(),
                    entity_kind: "UAVCTBR".to_string(),
                    delta_seconds: 1.0,
                    timestamp_ms: 1000,
                },
                Some(&PluginCommand {
                    mode_index: Some(20),
                    mode_keyword: Some("PointFlight".to_string()),
                    params: json!({
                        "point_lon": 120.1,
                        "point_lat": 30.2,
                        "point_hgt": 80.0,
                        "speed": 30.0
                    }),
                    force: true,
                    ..PluginCommand::default()
                }),
            )
            .expect("execution should work");

        assert_eq!(results.len(), 1);
        assert_eq!(results[0].plugin_name, "iagnt_dynamics_uav_ctbr");
        assert_eq!(results[0].state["metadata"]["active_mode_index"], 20);
        assert_eq!(
            results[0].state["metadata"]["point_flight_target"]["point_lon"],
            120.1
        );
        assert_eq!(results[0].state["scalar_speed_mps"], 22.0);
    }

    #[test]
    fn formation_builtin_tracks_leader_reference_after_motion_refactor() {
        let host = DynamicsHost::new();
        let bindings = AgentPluginSet {
            entity_kind: "GeneralMainPathFollower".to_string(),
            bindings: vec![PluginBinding {
                plugin_name: "iagnt_dynamics_general_mainpath_follower".to_string(),
                plugin_kind: PluginKind::Dynamics,
                plugin_keyword: Some("GeneralMainPathFollower".to_string()),
                is_default: true,
                settings: json!({
                    "follow_speed": 12.0,
                    "max_follow_speed": 24.0,
                    "catchup_gain": 0.25,
                    "arrival_distance": 2.0,
                    "max_vertical_speed": 4.0,
                    "vertical_gain": 0.5,
                    "formation_offset_meters": [-20.0, 0.0, 0.0]
                }),
                modes: vec![PluginModeDescriptor {
                    mode_index: 20,
                    mode_name: Some("LeaderFollow".to_string()),
                    mode_name_i18n: None,
                    mode_keyword: Some("LeaderFollow".to_string()),
                    mode_param_type: Some("FormationReference".to_string()),
                }],
            }],
        };

        let states = host
            .initialize_bindings(&bindings)
            .expect("initialization should work");
        let results = host
            .execute_default_cycle(
                &bindings,
                &states,
                &PluginExecutionContext {
                    sim_id: Some("sim-1".to_string()),
                    entity_id: "formation-wingman-1".to_string(),
                    entity_kind: "GeneralMainPathFollower".to_string(),
                    delta_seconds: 1.0,
                    timestamp_ms: 1000,
                },
                Some(&PluginCommand {
                    mode_index: Some(20),
                    mode_keyword: Some("LeaderFollow".to_string()),
                    params: json!({
                        "leader_id": "lead-1",
                        "leader_position_meters": [100.0, 0.0, 8.0],
                        "leader_velocity_mps": [8.0, 0.0, 0.0],
                        "follow_offset_meters": [-10.0, 0.0, 0.0]
                    }),
                    force: true,
                    ..PluginCommand::default()
                }),
            )
            .expect("execution should work");

        assert_eq!(results.len(), 1);
        assert_eq!(
            results[0].plugin_name,
            "iagnt_dynamics_general_mainpath_follower"
        );
        assert_eq!(results[0].state["metadata"]["active_mode_index"], 20);
        assert_eq!(
            results[0].state["metadata"]["follow_reference"]["leader_id"],
            "lead-1"
        );
        assert_eq!(
            results[0].state["metadata"]["follow_target_position_meters"][0],
            90.0
        );
        assert!(
            results[0].state["position_meters"][0]
                .as_f64()
                .unwrap_or_default()
                > 22.0
        );
    }
}
