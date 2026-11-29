mod airspace;
mod generic_plugin;
mod special;
mod surface;
mod tuning;

use crate::common::{EntityKinematics, first_number};
use gaeactor_model_sdk::PluginCommand;
pub(crate) use generic_plugin::GenericDynamicsPlugin;
use serde_json::{Value, json};
pub(crate) use tuning::{ProfileTuning, load_profile_tuning};

macro_rules! define_generic_dynamics_plugin {
    (
        $vis:vis struct $name:ident {
            id: $id:literal,
            name: $display_name:literal,
            supports: [$($supports:literal),* $(,)?],
            capabilities: [$($capabilities:literal),* $(,)?],
            profile: $profile:expr $(,)?
        }
    ) => {
        #[derive(Debug)]
        $vis struct $name;

        impl $name {
            const SPEC: $crate::plugins::dynamics::shared::GenericDynamicsPlugin =
                $crate::plugins::dynamics::shared::GenericDynamicsPlugin::new(
                    $id,
                    $display_name,
                    &[$($supports),*],
                    &[$($capabilities),*],
                    $profile,
                );
        }

        impl gaeactor_model_sdk::ModelPlugin for $name {
            fn descriptor(&self) -> gaeactor_model_sdk::PluginDescriptor {
                Self::SPEC.descriptor()
            }

            fn initialize_state(
                &self,
                binding: &gaeactor_model_sdk::PluginBinding,
            ) -> Result<serde_json::Value, gaeactor_model_sdk::PluginError> {
                Self::SPEC.initialize_state(binding)
            }

            fn execute(
                &self,
                binding: &gaeactor_model_sdk::PluginBinding,
                context: &gaeactor_model_sdk::PluginExecutionContext,
                current_state: &serde_json::Value,
                command: Option<&gaeactor_model_sdk::PluginCommand>,
            ) -> Result<gaeactor_model_sdk::PluginExecutionResult, gaeactor_model_sdk::PluginError>
            {
                Self::SPEC.execute(binding, context, current_state, command)
            }
        }
    };
}

pub(crate) use define_generic_dynamics_plugin;

#[allow(dead_code)]
#[derive(Debug, Clone, Copy, PartialEq, Eq)]
pub(crate) enum GenericDynamicsProfile {
    AirMover,
    Vtol,
    GroundVehicle,
    NavalSurface,
    Missile,
    ExternalBridge,
    Orbital,
    UnderwaterFlocking,
}

pub(crate) fn apply_generic_mode_effects(
    state: &mut EntityKinematics,
    settings: &Value,
    profile: GenericDynamicsProfile,
    command: &PluginCommand,
) {
    apply_common_mode_inputs(state, &command.params);
    let tuning = load_profile_tuning(settings, profile);

    match profile {
        GenericDynamicsProfile::AirMover | GenericDynamicsProfile::Vtol => {
            airspace::apply_mode(state, profile, &tuning, command);
        }
        GenericDynamicsProfile::GroundVehicle
        | GenericDynamicsProfile::NavalSurface
        | GenericDynamicsProfile::UnderwaterFlocking => {
            surface::apply_mode(state, profile, &tuning, command);
        }
        GenericDynamicsProfile::Missile
        | GenericDynamicsProfile::ExternalBridge
        | GenericDynamicsProfile::Orbital => {
            special::apply_mode(state, profile, &tuning, command);
        }
    }
}

pub(crate) fn step_generic_profile_motion(
    state: &mut EntityKinematics,
    settings: &Value,
    profile: GenericDynamicsProfile,
    delta_seconds: f64,
) {
    let tuning = load_profile_tuning(settings, profile);

    match profile {
        GenericDynamicsProfile::AirMover | GenericDynamicsProfile::Vtol => {
            airspace::step(state, profile, &tuning, delta_seconds);
        }
        GenericDynamicsProfile::GroundVehicle
        | GenericDynamicsProfile::NavalSurface
        | GenericDynamicsProfile::UnderwaterFlocking => {
            surface::step(state, profile, &tuning, delta_seconds);
        }
        GenericDynamicsProfile::Missile
        | GenericDynamicsProfile::ExternalBridge
        | GenericDynamicsProfile::Orbital => {
            special::step(state, profile, &tuning, delta_seconds);
        }
    }
}

pub(crate) fn extract_platform_reference(settings: &Value) -> Option<Value> {
    let lon = first_number(settings, &["platform_lon", "port_lon"])?;
    let lat = first_number(settings, &["platform_lat", "port_lat"])?;
    let alt = first_number(
        settings,
        &[
            "platform_alt",
            "port_alt",
            "target_altitude",
            "altitude",
            "hgt",
        ],
    )
    .unwrap_or(0.0);
    Some(json!({
        "lon": lon,
        "lat": lat,
        "alt": alt,
    }))
}

pub(crate) fn extract_navigation_target(params: &Value) -> Option<Value> {
    let lon = first_number(
        params,
        &["point_lon", "target_longitude", "lon", "longitude"],
    );
    let lat = first_number(params, &["point_lat", "target_latitude", "lat", "latitude"]);
    let hgt = first_number(params, &["point_hgt", "target_altitude", "altitude", "hgt"]);

    if lon.is_none() && lat.is_none() && hgt.is_none() {
        return None;
    }

    Some(json!({
        "lon": lon,
        "lat": lat,
        "hgt": hgt,
    }))
}

pub(crate) fn generic_profile_label(profile: GenericDynamicsProfile) -> &'static str {
    match profile {
        GenericDynamicsProfile::AirMover => "air_mover",
        GenericDynamicsProfile::Vtol => "vtol",
        GenericDynamicsProfile::GroundVehicle => "ground_vehicle",
        GenericDynamicsProfile::NavalSurface => "naval_surface",
        GenericDynamicsProfile::Missile => "missile",
        GenericDynamicsProfile::ExternalBridge => "external_bridge",
        GenericDynamicsProfile::Orbital => "orbital",
        GenericDynamicsProfile::UnderwaterFlocking => "underwater_flocking",
    }
}

pub(crate) fn generic_profile_event_type(profile: GenericDynamicsProfile) -> &'static str {
    match profile {
        GenericDynamicsProfile::AirMover => "air_mover_step",
        GenericDynamicsProfile::Vtol => "vtol_step",
        GenericDynamicsProfile::GroundVehicle => "ground_vehicle_step",
        GenericDynamicsProfile::NavalSurface => "naval_surface_step",
        GenericDynamicsProfile::Missile => "missile_step",
        GenericDynamicsProfile::ExternalBridge => "external_bridge_step",
        GenericDynamicsProfile::Orbital => "orbital_step",
        GenericDynamicsProfile::UnderwaterFlocking => "underwater_flocking_step",
    }
}

fn apply_common_mode_inputs(state: &mut EntityKinematics, params: &Value) {
    if let Some(target) = extract_navigation_target(params) {
        state
            .metadata
            .insert("navigation_target".to_string(), target);
    }
    if let Some(route) = params.get("waypoints").cloned() {
        state.metadata.insert("route".to_string(), route);
    }
    if let Some(speed) = first_number(
        params,
        &["speed", "target_speed", "platform_speed", "manual_c"],
    ) {
        state.scalar_speed_mps = Some(speed.abs());
    }
    if let Some(heading) = first_number(params, &["yaw", "heading", "azimuth", "target_heading"]) {
        state.attitude_deg[2] = heading;
    }
    if let Some(yaw_rate) = params.get("manual_r").and_then(Value::as_f64) {
        state.attitude_deg[2] += yaw_rate;
    }
    if let Some(roll_rate) = params.get("manual_t").and_then(Value::as_f64) {
        state.attitude_deg[0] = roll_rate;
    }
    if let Some(pitch_rate) = params.get("manual_b").and_then(Value::as_f64) {
        state.attitude_deg[1] = pitch_rate;
    }
}
