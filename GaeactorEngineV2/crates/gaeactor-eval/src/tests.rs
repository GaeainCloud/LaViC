use serde_json::json;

use crate::{EvaluationPlan, EvaluationReport};

#[test]
fn evaluation_plan_preserves_payload() {
    let plan = EvaluationPlan {
        payload: json!({"mission": "alpha"}),
    };

    assert_eq!(plan.payload["mission"], "alpha");
}

#[test]
fn evaluation_report_counts_consensus_params() {
    let report = EvaluationReport {
        consensus_params: vec![json!({"a": 1}), json!({"b": 2})],
        timestamp: "1970-01-01T00:00:00Z".to_string(),
    };

    assert_eq!(report.consensus_count(), 2);
}
