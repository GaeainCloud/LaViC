use super::shared::{GenericDynamicsProfile, define_generic_dynamics_plugin};

define_generic_dynamics_plugin!(
    pub(crate) struct LoiterMunitionPlugin {
        id: "iagnt_dynamics_loiter_munition",
        name: "Loiter Munition",
        supports: ["LoiterMunition", "munition"],
        capabilities: ["launch", "loiter", "target-update"],
        profile: GenericDynamicsProfile::AirMover,
    }
);
