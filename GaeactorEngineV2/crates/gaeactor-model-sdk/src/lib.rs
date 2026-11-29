mod error;
mod registry;
mod types;

pub use error::PluginError;
pub use registry::{ModelPlugin, PluginRegistry};
pub use types::{
    AgentPluginSet, PluginBinding, PluginCommand, PluginDescriptor, PluginExecutionContext,
    PluginExecutionResult, PluginKind, PluginModeDescriptor, binding_storage_key,
};

#[cfg(test)]
mod tests;
