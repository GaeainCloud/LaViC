use serde::{Deserialize, Serialize};

#[derive(Debug, Clone, Serialize, Deserialize)]
pub struct ReviewLoadCommand {
    pub reviewdata: String,
    pub operate: String,
}

#[derive(Debug, Clone, Serialize, Deserialize)]
pub struct ReviewControlCommand {
    pub ctrltype: String,
    pub ctrlparam: String,
    pub simid: Option<String>,
    pub record_sig: Option<String>,
}

#[derive(Debug, Clone, Serialize, Deserialize)]
pub struct ReviewSummary {
    pub simid: String,
    pub i_time_stamp_start: i64,
}

#[derive(Debug, Clone, Serialize, Deserialize)]
pub struct LogDirInfo {
    pub log_dir: String,
    pub debug_dir: String,
}

impl Default for LogDirInfo {
    fn default() -> Self {
        Self {
            log_dir: "./logs".to_string(),
            debug_dir: "./debug".to_string(),
        }
    }
}
