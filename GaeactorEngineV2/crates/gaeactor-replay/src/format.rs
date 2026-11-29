use chrono::Utc;
use serde::{Deserialize, Serialize};

use crate::DeltaFrame;

pub const REPLAY_FILE_FORMAT: &str = "gaeactor-replay.ndjson.gz.v1";

#[derive(Debug, Clone, Serialize, Deserialize)]
pub struct PersistedReplayFrame {
    pub format: String,
    pub persisted_at: String,
    pub frame: DeltaFrame,
}

impl PersistedReplayFrame {
    pub fn from_frame(frame: DeltaFrame) -> Self {
        Self {
            format: REPLAY_FILE_FORMAT.to_string(),
            persisted_at: Utc::now().to_rfc3339(),
            frame,
        }
    }
}
