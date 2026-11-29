use super::shared::{GenericDynamicsProfile, define_generic_dynamics_plugin};

define_generic_dynamics_plugin!(
    pub(crate) struct EvtolSimplePlugin {
        id: "iagnt_dynamics_evtol_simple",
        name: "EVTOL Simple",
        supports: ["EVTOLSimple", "evtol"],
        capabilities: ["vertical-flight", "hover", "platform-return"],
        profile: GenericDynamicsProfile::Vtol,
    }
);
