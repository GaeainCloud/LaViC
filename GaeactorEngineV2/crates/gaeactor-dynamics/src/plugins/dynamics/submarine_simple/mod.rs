use super::shared::{GenericDynamicsProfile, define_generic_dynamics_plugin};

define_generic_dynamics_plugin!(
    pub(crate) struct SubmarineSimplePlugin {
        id: "iagnt_dynamics_submarine_simple",
        name: "Submarine Simple",
        supports: ["SubmarineShip", "submarine"],
        capabilities: ["port-return", "heading-change", "route-following"],
        profile: GenericDynamicsProfile::NavalSurface,
    }
);
