mod decorators;
mod dynamics;
mod planners;
mod propagators;
mod schedulers;
mod sensor_clusters;

pub(crate) use dynamics::builtin_generic_dynamics_plugins;

pub use decorators::PassthroughVarDecoratorPlugin;
pub use dynamics::{
    GeneralMainPathFollowerPlugin, ShipSimplePlugin, SimpleKinematicsPlugin, UavCtbrPlugin,
};
pub use planners::RouteFollowingPlannerPlugin;
pub use propagators::{
    FreeSpaceP2pPropagatorPlugin, FreeSpaceRadarPropagatorPlugin, GenericPropagatorPlugin,
};
pub use schedulers::ModeDispatchSchedulerPlugin;
pub use sensor_clusters::{
    DirectSensorClusterPlugin, PayloadSensorClusterPlugin, SimpleDetectionSensorClusterPlugin,
};
