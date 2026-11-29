use crate::common::first_number;
use serde_json::Value;

use super::GenericDynamicsProfile;

#[derive(Debug, Clone, Copy)]
pub(crate) struct ProfileTuning {
    pub default_speed: f64,
    pub max_speed: f64,
    pub climb_rate: f64,
    pub heading_deg: Option<f64>,
    pub altitude_m: Option<f64>,
}

pub(crate) fn load_profile_tuning(
    settings: &Value,
    profile: GenericDynamicsProfile,
) -> ProfileTuning {
    ProfileTuning {
        default_speed: resolve_profile_default_speed(settings, profile),
        max_speed: resolve_profile_max_speed(settings, profile),
        climb_rate: resolve_profile_climb_rate(settings, profile),
        heading_deg: resolve_profile_heading(settings),
        altitude_m: resolve_profile_altitude(settings),
    }
}

fn resolve_profile_default_speed(settings: &Value, profile: GenericDynamicsProfile) -> f64 {
    match profile {
        GenericDynamicsProfile::AirMover => first_number(
            settings,
            &["cruise_speed", "V_min", "platform_speed", "speed"],
        )
        .unwrap_or(25.0),
        GenericDynamicsProfile::Vtol => first_number(
            settings,
            &["cruise_speed", "V_min", "platform_speed", "speed"],
        )
        .unwrap_or(15.0),
        GenericDynamicsProfile::GroundVehicle => {
            first_number(settings, &["cruise_speed", "platform_speed", "speed"]).unwrap_or(8.0)
        }
        GenericDynamicsProfile::NavalSurface => {
            first_number(settings, &["port_speed", "cruise_speed", "V_min", "speed"]).unwrap_or(8.0)
        }
        GenericDynamicsProfile::Missile => first_number(settings, &["max_speed", "speed"])
            .or_else(|| nested_first_number(settings, "missileConfigs", &["max_speed"]))
            .unwrap_or(120.0),
        GenericDynamicsProfile::ExternalBridge => 0.0,
        GenericDynamicsProfile::Orbital => first_number(settings, &["speed"]).unwrap_or(1000.0),
        GenericDynamicsProfile::UnderwaterFlocking => {
            first_number(settings, &["cruise_speed", "speed"]).unwrap_or(3.0)
        }
    }
}

fn resolve_profile_max_speed(settings: &Value, profile: GenericDynamicsProfile) -> f64 {
    match profile {
        GenericDynamicsProfile::AirMover => {
            first_number(settings, &["V_max", "max_forward_speed", "max_speed"]).unwrap_or(80.0)
        }
        GenericDynamicsProfile::Vtol => {
            first_number(settings, &["V_max", "max_forward_speed", "max_speed"]).unwrap_or(30.0)
        }
        GenericDynamicsProfile::GroundVehicle => {
            first_number(settings, &["V_max", "max_speed", "speed"]).unwrap_or(15.0)
        }
        GenericDynamicsProfile::NavalSurface => {
            first_number(settings, &["V_max", "max_speed", "speed"]).unwrap_or(18.0)
        }
        GenericDynamicsProfile::Missile => first_number(settings, &["max_speed"])
            .or_else(|| nested_first_number(settings, "missileConfigs", &["max_speed"]))
            .unwrap_or(850.0),
        GenericDynamicsProfile::ExternalBridge => 0.0,
        GenericDynamicsProfile::Orbital => first_number(settings, &["speed"]).unwrap_or(1000.0),
        GenericDynamicsProfile::UnderwaterFlocking => {
            first_number(settings, &["max_speed", "speed"]).unwrap_or(6.0)
        }
    }
}

fn resolve_profile_climb_rate(settings: &Value, profile: GenericDynamicsProfile) -> f64 {
    match profile {
        GenericDynamicsProfile::AirMover | GenericDynamicsProfile::Vtol => first_number(
            settings,
            &["max_climb_rate", "max_vertical_accel", "h_slow"],
        )
        .unwrap_or(5.0),
        GenericDynamicsProfile::Missile => {
            first_number(settings, &["max_acceleration"]).unwrap_or(100.0) / 10.0
        }
        GenericDynamicsProfile::UnderwaterFlocking => 1.0,
        GenericDynamicsProfile::GroundVehicle
        | GenericDynamicsProfile::NavalSurface
        | GenericDynamicsProfile::ExternalBridge
        | GenericDynamicsProfile::Orbital => 0.0,
    }
}

fn resolve_profile_heading(settings: &Value) -> Option<f64> {
    first_number(
        settings,
        &["port_azimuth", "platform_azimuth", "azimuth", "heading"],
    )
}

fn resolve_profile_altitude(settings: &Value) -> Option<f64> {
    first_number(
        settings,
        &[
            "platform_alt",
            "port_alt",
            "target_altitude",
            "altitude",
            "hgt",
        ],
    )
}

fn nested_first_number(settings: &Value, key: &str, candidates: &[&str]) -> Option<f64> {
    settings
        .get(key)
        .and_then(|value| first_number(value, candidates))
}
