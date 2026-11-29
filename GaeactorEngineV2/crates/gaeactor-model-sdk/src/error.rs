use thiserror::Error;

#[derive(Debug, Error)]
pub enum PluginError {
    #[error("plugin `{0}` already registered")]
    DuplicatePlugin(String),
    #[error("plugin `{0}` is not registered")]
    UnknownPlugin(String),
    #[error("binding for plugin `{plugin}` is invalid: {reason}")]
    InvalidBinding { plugin: String, reason: String },
    #[error("execution for plugin `{plugin}` failed: {reason}")]
    ExecutionFailed { plugin: String, reason: String },
}
