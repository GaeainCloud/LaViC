use super::shared::{GenericDynamicsProfile, define_generic_dynamics_plugin};

define_generic_dynamics_plugin!(
    pub(crate) struct VehicleSimplePlugin {
        id: "iagnt_dynamics_vehicle_simple",
        name: "Vehicle Simple",
        supports: ["vehicleSimple", "vehicle"],
        capabilities: ["ground-motion", "route-following"],
        profile: GenericDynamicsProfile::GroundVehicle,
    }
);
