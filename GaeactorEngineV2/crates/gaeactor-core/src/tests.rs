use super::{AgentBatch, EngineStatus, EvaluationResult, LogDirInfo, RuntimeSnapshot};

#[test]
fn engine_status_maps_to_backend_status_labels() {
    assert_eq!(EngineStatus::Ready.as_backend_status(), "ready");
    assert_eq!(EngineStatus::Running.as_backend_status(), "running");
    assert_eq!(EngineStatus::Paused.as_backend_status(), "paused");
    assert_eq!(EngineStatus::Stopped.as_backend_status(), "stopped");
    assert_eq!(EngineStatus::Reviewing.as_backend_status(), "reviewing");
}

#[test]
fn default_values_match_phase_one_runtime_expectations() {
    assert_eq!(AgentBatch::default().agent_count(), 0);
    assert_eq!(EvaluationResult::default().consensus_params.len(), 0);
    assert_eq!(
        EvaluationResult::default().timestamp,
        "1970-01-01T00:00:00Z"
    );
    assert_eq!(LogDirInfo::default().log_dir, "./logs");
    assert_eq!(LogDirInfo::default().debug_dir, "./debug");
    assert!(!RuntimeSnapshot::default().scene_configured);
    assert!(!RuntimeSnapshot::default().script_debug_enabled);
    assert!(RuntimeSnapshot::default().script_debug_agent_id.is_none());
}
