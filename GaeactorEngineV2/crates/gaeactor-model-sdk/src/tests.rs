use std::sync::Arc;

use serde_json::{Value, json};

use crate::{
    ModelPlugin, PluginBinding, PluginCommand, PluginDescriptor, PluginError,
    PluginExecutionContext, PluginExecutionResult, PluginKind, PluginRegistry,
};

#[derive(Debug)]
struct EchoPlugin;

impl ModelPlugin for EchoPlugin {
    fn descriptor(&self) -> PluginDescriptor {
        PluginDescriptor {
            id: "echo-plugin".to_string(),
            name: "Echo".to_string(),
            version: "0.1.0".to_string(),
            kind: PluginKind::GenericService,
            supports: vec!["generic".to_string()],
            capabilities: vec!["echo".to_string()],
        }
    }

    fn initialize_state(&self, binding: &PluginBinding) -> Result<Value, PluginError> {
        Ok(json!({
            "plugin": binding.plugin_name,
            "initialized": true,
        }))
    }

    fn execute(
        &self,
        binding: &PluginBinding,
        _context: &PluginExecutionContext,
        current_state: &Value,
        command: Option<&PluginCommand>,
    ) -> Result<PluginExecutionResult, PluginError> {
        Ok(PluginExecutionResult {
            state: json!({
                "binding": binding.plugin_name,
                "state": current_state,
                "command": command.map(|item| item.mode_keyword.clone()),
            }),
            emitted_events: vec![json!({"event": "echo"})],
            diagnostics: vec!["ok".to_string()],
        })
    }
}

#[test]
fn registry_registers_and_executes_plugins() {
    let mut registry = PluginRegistry::new();
    registry
        .register(Arc::new(EchoPlugin))
        .expect("registration should work");

    let binding = PluginBinding {
        plugin_name: "echo-plugin".to_string(),
        plugin_kind: PluginKind::GenericService,
        plugin_keyword: Some("echo".to_string()),
        is_default: true,
        settings: Value::Null,
        modes: Vec::new(),
    };

    let initialized_state = registry
        .initialize_state(&binding)
        .expect("state initialization should work");
    assert_eq!(initialized_state["initialized"], true);

    let result = registry
        .execute(
            &binding,
            &PluginExecutionContext {
                sim_id: Some("sim-1".to_string()),
                entity_id: "entity-1".to_string(),
                entity_kind: "generic".to_string(),
                delta_seconds: 1.0,
                timestamp_ms: 1234,
            },
            &initialized_state,
            Some(&PluginCommand {
                mode_keyword: Some("ping".to_string()),
                ..PluginCommand::default()
            }),
        )
        .expect("execution should work");

    assert_eq!(result.state["binding"], "echo-plugin");
    assert_eq!(result.state["command"], "ping");
    assert_eq!(result.emitted_events.len(), 1);
}

#[test]
fn registry_rejects_duplicate_plugin_ids() {
    let mut registry = PluginRegistry::new();
    registry
        .register(Arc::new(EchoPlugin))
        .expect("first registration should work");

    let err = registry
        .register(Arc::new(EchoPlugin))
        .expect_err("duplicate registrations should fail");
    assert!(matches!(err, PluginError::DuplicatePlugin(name) if name == "echo-plugin"));
}
