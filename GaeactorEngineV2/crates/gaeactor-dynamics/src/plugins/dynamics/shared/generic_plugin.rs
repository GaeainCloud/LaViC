use gaeactor_model_sdk::{
    ModelPlugin, PluginBinding, PluginCommand, PluginDescriptor, PluginError,
    PluginExecutionContext, PluginExecutionResult, PluginKind,
};
use serde_json::{Value, json};

use super::{
    GenericDynamicsProfile, apply_generic_mode_effects, extract_platform_reference,
    generic_profile_event_type, generic_profile_label, load_profile_tuning,
    step_generic_profile_motion,
};
use crate::common::{
    apply_mode_command, deserialize_or_default, kinematics_from_settings, serialize_kinematics,
};

#[derive(Debug, Clone)]
pub(crate) struct GenericDynamicsPlugin {
    id: &'static str,
    name: &'static str,
    supports: &'static [&'static str],
    capabilities: &'static [&'static str],
    profile: GenericDynamicsProfile,
}

impl GenericDynamicsPlugin {
    pub(crate) const fn new(
        id: &'static str,
        name: &'static str,
        supports: &'static [&'static str],
        capabilities: &'static [&'static str],
        profile: GenericDynamicsProfile,
    ) -> Self {
        Self {
            id,
            name,
            supports,
            capabilities,
            profile,
        }
    }
}

impl ModelPlugin for GenericDynamicsPlugin {
    fn descriptor(&self) -> PluginDescriptor {
        PluginDescriptor {
            id: self.id.to_string(),
            name: self.name.to_string(),
            version: "0.1.0".to_string(),
            kind: PluginKind::Dynamics,
            supports: self
                .supports
                .iter()
                .map(|item| (*item).to_string())
                .collect(),
            capabilities: self
                .capabilities
                .iter()
                .map(|item| (*item).to_string())
                .collect(),
        }
    }

    fn initialize_state(&self, binding: &PluginBinding) -> Result<Value, PluginError> {
        let tuning = load_profile_tuning(&binding.settings, self.profile);
        let mut state = kinematics_from_settings(&binding.plugin_name, &binding.settings);
        state.scalar_speed_mps = Some(tuning.default_speed);
        if let Some(heading) = tuning.heading_deg {
            state.attitude_deg[2] = heading;
        }
        if let Some(altitude) = tuning.altitude_m {
            state.position_meters[2] = altitude;
        }
        state.metadata.insert(
            "profile".to_string(),
            json!(generic_profile_label(self.profile)),
        );
        state
            .metadata
            .insert("binding_settings".to_string(), binding.settings.clone());
        if let Some(platform_reference) = extract_platform_reference(&binding.settings) {
            state
                .metadata
                .insert("platform_reference".to_string(), platform_reference);
        }
        Ok(serialize_kinematics(state))
    }

    fn execute(
        &self,
        binding: &PluginBinding,
        context: &PluginExecutionContext,
        current_state: &Value,
        command: Option<&PluginCommand>,
    ) -> Result<PluginExecutionResult, PluginError> {
        let mut state = deserialize_or_default(current_state, &context.entity_id);
        state.entity_id = context.entity_id.clone();
        state.metadata.insert(
            "profile".to_string(),
            json!(generic_profile_label(self.profile)),
        );
        state
            .metadata
            .insert("binding_settings".to_string(), binding.settings.clone());

        if let Some(command) = command {
            apply_mode_command(&mut state, command);
            apply_generic_mode_effects(&mut state, &binding.settings, self.profile, command);
        }

        step_generic_profile_motion(
            &mut state,
            &binding.settings,
            self.profile,
            context.delta_seconds,
        );

        Ok(PluginExecutionResult {
            state: serialize_kinematics(state),
            emitted_events: vec![json!({
                "type": generic_profile_event_type(self.profile),
                "plugin": binding.plugin_name,
            })],
            diagnostics: vec![format!(
                "{} dynamics step completed",
                generic_profile_label(self.profile)
            )],
        })
    }
}
