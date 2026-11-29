use serde::{Deserialize, Serialize};

#[derive(Debug, Clone, Copy, PartialEq, Eq, Serialize, Deserialize, Default)]
#[serde(rename_all = "snake_case")]
pub enum EngineStatus {
    #[default]
    Ready,
    Running,
    Paused,
    Stopped,
    Reviewing,
}

impl EngineStatus {
    pub fn as_backend_status(self) -> &'static str {
        match self {
            EngineStatus::Ready => "ready",
            EngineStatus::Running => "running",
            EngineStatus::Paused => "paused",
            EngineStatus::Stopped => "stopped",
            EngineStatus::Reviewing => "reviewing",
        }
    }
}
