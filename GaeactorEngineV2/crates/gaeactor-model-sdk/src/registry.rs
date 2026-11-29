use std::{collections::BTreeMap, fmt, sync::Arc};

use serde_json::Value;

use crate::{
    error::PluginError,
    types::{
        PluginBinding, PluginCommand, PluginDescriptor, PluginExecutionContext,
        PluginExecutionResult, PluginKind,
    },
};

pub trait ModelPlugin: Send + Sync {
    fn descriptor(&self) -> PluginDescriptor;

    fn validate_binding(&self, _binding: &PluginBinding) -> Result<(), PluginError> {
        Ok(())
    }

    fn initialize_state(&self, _binding: &PluginBinding) -> Result<Value, PluginError> {
        Ok(Value::Null)
    }

    fn execute(
        &self,
        binding: &PluginBinding,
        context: &PluginExecutionContext,
        current_state: &Value,
        command: Option<&PluginCommand>,
    ) -> Result<PluginExecutionResult, PluginError>;
}

#[derive(Clone, Default)]
pub struct PluginRegistry {
    plugins: BTreeMap<String, Arc<dyn ModelPlugin>>,
}

impl PluginRegistry {
    pub fn new() -> Self {
        Self::default()
    }

    pub fn register(&mut self, plugin: Arc<dyn ModelPlugin>) -> Result<(), PluginError> {
        let descriptor = plugin.descriptor();
        let plugin_id = descriptor.id;
        if self.plugins.contains_key(&plugin_id) {
            return Err(PluginError::DuplicatePlugin(plugin_id));
        }

        self.plugins.insert(plugin_id, plugin);
        Ok(())
    }

    pub fn len(&self) -> usize {
        self.plugins.len()
    }

    pub fn is_empty(&self) -> bool {
        self.plugins.is_empty()
    }

    pub fn contains(&self, plugin_name: &str) -> bool {
        self.plugins.contains_key(plugin_name)
    }

    pub fn descriptors(&self) -> Vec<PluginDescriptor> {
        self.plugins
            .values()
            .map(|plugin| plugin.descriptor())
            .collect()
    }

    pub fn descriptors_by_kind(&self, kind: PluginKind) -> Vec<PluginDescriptor> {
        self.plugins
            .values()
            .map(|plugin| plugin.descriptor())
            .filter(|descriptor| descriptor.kind == kind)
            .collect()
    }

    pub fn initialize_state(&self, binding: &PluginBinding) -> Result<Value, PluginError> {
        let plugin = self.get(&binding.plugin_name)?;
        plugin.validate_binding(binding)?;
        plugin.initialize_state(binding)
    }

    pub fn execute(
        &self,
        binding: &PluginBinding,
        context: &PluginExecutionContext,
        current_state: &Value,
        command: Option<&PluginCommand>,
    ) -> Result<PluginExecutionResult, PluginError> {
        let plugin = self.get(&binding.plugin_name)?;
        plugin.validate_binding(binding)?;
        plugin.execute(binding, context, current_state, command)
    }

    fn get(&self, plugin_name: &str) -> Result<Arc<dyn ModelPlugin>, PluginError> {
        self.plugins
            .get(plugin_name)
            .cloned()
            .ok_or_else(|| PluginError::UnknownPlugin(plugin_name.to_string()))
    }
}

impl fmt::Debug for PluginRegistry {
    fn fmt(&self, f: &mut fmt::Formatter<'_>) -> fmt::Result {
        f.debug_struct("PluginRegistry")
            .field("plugin_ids", &self.plugins.keys().collect::<Vec<_>>())
            .finish()
    }
}
