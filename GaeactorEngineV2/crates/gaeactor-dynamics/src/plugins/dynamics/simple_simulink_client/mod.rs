use super::shared::{GenericDynamicsProfile, define_generic_dynamics_plugin};

define_generic_dynamics_plugin!(
    pub(crate) struct SimpleSimulinkClientPlugin {
        id: "iagnt_dynamics_simple_simulink_client",
        name: "Simple Simulink Client",
        supports: ["SimulinkClient", "external-bridge"],
        capabilities: ["external-bridge", "command-cache"],
        profile: GenericDynamicsProfile::ExternalBridge,
    }
);
