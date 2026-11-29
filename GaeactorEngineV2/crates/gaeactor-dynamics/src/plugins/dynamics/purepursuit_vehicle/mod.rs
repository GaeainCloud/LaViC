use super::shared::{GenericDynamicsProfile, define_generic_dynamics_plugin};

define_generic_dynamics_plugin!(
    pub(crate) struct PurePursuitVehiclePlugin {
        id: "iagnt_dynamics_purepursuit_vehicle",
        name: "Pure Pursuit Vehicle",
        supports: ["PurepursuitVehicle", "vehicle"],
        capabilities: ["ground-motion", "route-following"],
        profile: GenericDynamicsProfile::GroundVehicle,
    }
);
