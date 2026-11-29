use super::shared::{GenericDynamicsProfile, define_generic_dynamics_plugin};

define_generic_dynamics_plugin!(
    pub(crate) struct TractorPlugin {
        id: "iagnt_dynamics_tractor",
        name: "Tractor Planner",
        supports: ["tractorPlanner", "ground-support"],
        capabilities: ["ground-motion", "tractor-route"],
        profile: GenericDynamicsProfile::GroundVehicle,
    }
);
