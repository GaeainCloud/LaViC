use std::sync::Arc;

use gaeactor_model_sdk::ModelPlugin;

mod afs_brawler;
mod afsim_air_mover;
mod aircraft_pushback;
mod aircraft_taxi;
mod carrier_based_aircraft;
mod evtol_simple;
mod general_main_path_follower;
mod linear_trajectory;
mod loiter_munition;
mod missile_targeting;
mod purepursuit_vehicle;
mod sgp4;
mod shared;
mod ship_simple;
mod simple_kinematics;
mod simple_simulink_client;
mod submarine_simple;
mod tractor;
mod uav_ctbr;
mod uuv_flocking;
mod vehicle_simple;
mod vehicle_stanley;

pub(crate) fn builtin_generic_dynamics_plugins() -> Vec<Arc<dyn ModelPlugin>> {
    vec![
        Arc::new(afsim_air_mover::plugin()),
        Arc::new(afs_brawler::plugin()),
        Arc::new(aircraft_pushback::AircraftPushbackPlugin),
        Arc::new(aircraft_taxi::AircraftTaxiPlugin),
        Arc::new(carrier_based_aircraft::CarrierBasedAircraftPlugin),
        Arc::new(evtol_simple::EvtolSimplePlugin),
        Arc::new(linear_trajectory::LinearTrajectoryPlugin),
        Arc::new(loiter_munition::LoiterMunitionPlugin),
        Arc::new(missile_targeting::MissileTargetingPlugin),
        Arc::new(purepursuit_vehicle::PurePursuitVehiclePlugin),
        Arc::new(sgp4::Sgp4Plugin),
        Arc::new(simple_simulink_client::SimpleSimulinkClientPlugin),
        Arc::new(submarine_simple::SubmarineSimplePlugin),
        Arc::new(tractor::TractorPlugin),
        Arc::new(uuv_flocking::UuvFlockingPlugin),
        Arc::new(vehicle_simple::VehicleSimplePlugin),
        Arc::new(vehicle_stanley::VehicleStanleyPlugin),
    ]
}

pub use general_main_path_follower::GeneralMainPathFollowerPlugin;
pub use ship_simple::ShipSimplePlugin;
pub use simple_kinematics::SimpleKinematicsPlugin;
pub use uav_ctbr::UavCtbrPlugin;
