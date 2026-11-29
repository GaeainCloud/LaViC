use super::shared::GenericDynamicsPlugin;
use super::shared::GenericDynamicsProfile;

pub(crate) fn plugin() -> GenericDynamicsPlugin {
    GenericDynamicsPlugin::new(
        "iagnt_dynamics_afsim_air_mover",
        "AFSim Air Mover",
        &["AFSimAirMover", "fixed-wing"],
        &["mode-catalog", "heading-change", "route-following"],
        GenericDynamicsProfile::AirMover,
    )
}
