use super::shared::{GenericDynamicsProfile, define_generic_dynamics_plugin};

define_generic_dynamics_plugin!(
    pub(crate) struct AircraftTaxiPlugin {
        id: "iagnt_dynamics_aircraft_taxi",
        name: "Aircraft Taxi",
        supports: ["aircraftTaxi", "ground-support"],
        capabilities: ["ground-motion", "taxi-route"],
        profile: GenericDynamicsProfile::GroundVehicle,
    }
);
