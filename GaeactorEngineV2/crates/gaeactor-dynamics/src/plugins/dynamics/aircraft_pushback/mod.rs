use super::shared::{GenericDynamicsProfile, define_generic_dynamics_plugin};

define_generic_dynamics_plugin!(
    pub(crate) struct AircraftPushbackPlugin {
        id: "iagnt_dynamics_aircraft_pushback",
        name: "Aircraft Pushback",
        supports: ["aircraftPushback", "ground-support"],
        capabilities: ["ground-motion", "pushback"],
        profile: GenericDynamicsProfile::GroundVehicle,
    }
);
