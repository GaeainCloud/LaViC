use super::shared::{GenericDynamicsProfile, define_generic_dynamics_plugin};

define_generic_dynamics_plugin!(
    pub(crate) struct VehicleStanleyPlugin {
        id: "iagnt_dynamics_vehicle_stanley",
        name: "Vehicle Stanley",
        supports: ["PursuerMission", "vehicle"],
        capabilities: ["ground-motion", "stanley-controller", "route-following"],
        profile: GenericDynamicsProfile::GroundVehicle,
    }
);
