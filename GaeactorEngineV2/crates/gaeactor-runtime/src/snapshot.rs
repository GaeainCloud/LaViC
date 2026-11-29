use gaeactor_core::{RuntimeSnapshot, SceneSnapshot, UnitPolicySnapshot};
use serde_json::Value;

use crate::{
    state::SimulationState,
    support::{
        available_plugin_kind_counts, total_action_template_count, total_plugin_binding_count,
        total_runtime_plugin_state_count,
    },
};

pub(crate) fn build_runtime_snapshot(state: &SimulationState) -> RuntimeSnapshot {
    RuntimeSnapshot {
        status: state.status.as_backend_status().to_string(),
        simid: state.active_sim_id.clone(),
        agent_count: state.entity_catalog.count(),
        runtime_agent_count: state.runtime_entity_catalog.count(),
        runtime_pattern_count: state.runtime_pattern_catalog.len(),
        timeline_count: state.timeline_catalog.len(),
        event_count: state.event_log.events.len(),
        transmission_count: state.transmission_bus.total_messages(),
        replay_frame_count: state.replay_recorder.frame_count(),
        entity_kinds: state.entity_catalog.by_kind(),
        runtime_entity_kinds: state.runtime_entity_catalog.by_kind(),
        plugin_template_count: state.design_plugin_catalog.len(),
        runtime_plugin_agent_count: state.runtime_plugin_catalog.len(),
        runtime_plugin_binding_count: total_plugin_binding_count(&state.runtime_plugin_catalog),
        runtime_plugin_state_count: total_runtime_plugin_state_count(&state.runtime_plugin_states),
        action_template_count: total_action_template_count(&state.design_action_catalog),
        runtime_action_agent_count: state.runtime_action_catalog.len(),
        available_plugin_count: state.dynamics_host.descriptors().len(),
        available_plugin_kinds: available_plugin_kind_counts(&state.dynamics_host),
        review_session_loaded: state.review_session.loaded,
        scene_configured: state.scene_definition.is_some(),
        scene_definition: state.scene_definition.as_ref().map(|scene| SceneSnapshot {
            scene_id: scene.scene_id.clone(),
            description: scene.description.clone(),
            coordinate_reference: scene.coordinate_reference.clone(),
        }),
        unit_policy: state.unit_policy.as_ref().map(|policy| UnitPolicySnapshot {
            distance_unit: policy.distance_unit.clone(),
            angle_unit: policy.angle_unit.clone(),
            velocity_unit: policy.velocity_unit.clone(),
        }),
        has_experiment_config: state.last_experiment_config.is_some(),
        script_debug_enabled: state.script_debug_enabled,
        script_debug_agent_id: state.script_debug_agent_id.clone(),
        script_coverage: state.script_inventory.snapshot(),
    }
}

pub(crate) fn runtime_snapshot_payload(snapshot: &RuntimeSnapshot) -> Value {
    serde_json::to_value(snapshot).expect("runtime snapshot should serialize")
}
