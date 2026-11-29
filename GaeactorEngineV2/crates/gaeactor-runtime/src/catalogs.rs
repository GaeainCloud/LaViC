use std::collections::BTreeMap;

use gaeactor_core::PoiCommandParameter;
use gaeactor_entity::{EntityCatalog, EntityRecord};
use gaeactor_model_sdk::{
    AgentPluginSet, PluginBinding, PluginCommand, PluginKind, PluginModeDescriptor,
};
use serde_json::{Map, Value, json};

use crate::{
    action_template::ActionTemplate,
    state::{SharedSimulationRuntime, SimulationState},
};

const GENERIC_PROPAGATOR_PLUGIN: &str = "iagnt_propagator_generic";
const PAYLOAD_SENSOR_CLUSTER_PLUGIN: &str = "iagnt_sensorcluster_payload";

impl SharedSimulationRuntime {
    pub(crate) fn build_design_plugin_catalog(
        entity_catalog: &EntityCatalog,
    ) -> BTreeMap<String, AgentPluginSet> {
        let mut catalog = BTreeMap::new();

        for entity in &entity_catalog.entities {
            let plugin_set = Self::extract_plugins_from_design_entity(entity);
            if plugin_set.binding_count() > 0 {
                catalog.insert(entity.entity_kind.clone(), plugin_set);
            }
        }

        catalog
    }

    pub(crate) fn build_design_action_catalog(
        entity_catalog: &EntityCatalog,
    ) -> BTreeMap<String, BTreeMap<String, ActionTemplate>> {
        let mut catalog = BTreeMap::new();

        for entity in &entity_catalog.entities {
            let actions = Self::extract_actions_from_design_entity(entity);
            if !actions.is_empty() {
                catalog.insert(entity.entity_kind.clone(), actions);
            }
        }

        catalog
    }

    fn extract_plugins_from_design_entity(entity: &EntityRecord) -> AgentPluginSet {
        let mut bindings = Self::extract_mission_dynamics_bindings(&entity.payload);
        let scheduler_bindings = Self::extract_runtime_scheduler_bindings(&entity.payload);
        let path_planner_bindings = Self::extract_path_planner_bindings(&entity.payload);
        let var_decorator_bindings = Self::extract_var_decorator_bindings(&entity.payload);
        let propagator_bindings = Self::extract_propagator_bindings(&entity.payload);
        let sensor_cluster_bindings = Self::extract_sensor_cluster_bindings(&entity.payload);

        if scheduler_bindings.is_empty() {
            if let Some(derived) = Self::derive_scheduler_binding(&bindings) {
                bindings.push(derived);
            }
        } else {
            bindings.extend(scheduler_bindings);
        }

        bindings.extend(path_planner_bindings);
        bindings.extend(var_decorator_bindings);
        bindings.extend(propagator_bindings);
        bindings.extend(sensor_cluster_bindings);

        AgentPluginSet {
            entity_kind: entity.entity_kind.clone(),
            bindings,
        }
    }

    fn extract_actions_from_design_entity(
        entity: &EntityRecord,
    ) -> BTreeMap<String, ActionTemplate> {
        entity
            .payload
            .get("axns")
            .and_then(Value::as_array)
            .into_iter()
            .flatten()
            .filter_map(Self::extract_action_template)
            .map(|template| (template.action_keyword.clone(), template))
            .collect()
    }

    fn extract_action_template(item: &Value) -> Option<ActionTemplate> {
        if item
            .get("axnActivated")
            .and_then(Value::as_bool)
            .is_some_and(|activated| !activated)
        {
            return None;
        }

        let action_keyword = item
            .get("axnKeyword")
            .and_then(Value::as_str)
            .filter(|value| !value.is_empty())?
            .to_string();
        let raw_script = item
            .get("axnScript")
            .and_then(Value::as_array)
            .into_iter()
            .flatten()
            .filter_map(Value::as_str)
            .map(ToString::to_string)
            .collect::<Vec<_>>();
        let dyn_set_mode = raw_script
            .iter()
            .find_map(|line| Self::parse_dyn_set_mode_script(line));

        Some(ActionTemplate {
            script_id: item
                .get("scriptId")
                .and_then(Value::as_str)
                .map(ToString::to_string),
            action_keyword,
            action_name: item
                .get("axnNameI18n")
                .and_then(Value::as_str)
                .or_else(|| item.get("axnName").and_then(Value::as_str))
                .map(ToString::to_string),
            action_type_ooda: item
                .get("actionTypeOODA")
                .and_then(Value::as_str)
                .filter(|value| !value.trim().is_empty())
                .map(ToString::to_string),
            dynamics_keyword: dyn_set_mode
                .as_ref()
                .and_then(|value| value.get("dynamicsKeyword"))
                .and_then(Value::as_str)
                .map(ToString::to_string),
            mode_index: dyn_set_mode
                .as_ref()
                .and_then(|value| value.get("modeIndex"))
                .and_then(Value::as_i64)
                .map(|value| value as i32),
            force: dyn_set_mode
                .as_ref()
                .and_then(|value| value.get("force"))
                .and_then(Value::as_bool)
                .unwrap_or(true),
            param_order: dyn_set_mode
                .as_ref()
                .and_then(|value| value.get("paramOrder"))
                .and_then(Value::as_array)
                .map(|items| {
                    items
                        .iter()
                        .filter_map(Value::as_str)
                        .map(ToString::to_string)
                        .collect()
                })
                .unwrap_or_default(),
            default_params: Self::extract_action_default_params(item),
            raw_script,
        })
    }

    fn extract_mission_dynamics_bindings(payload: &Value) -> Vec<PluginBinding> {
        payload
            .get("missionableDynamics")
            .and_then(Value::as_array)
            .into_iter()
            .flatten()
            .filter_map(|item| {
                let plugin_name = item
                    .get("dynPluginName")
                    .and_then(Value::as_str)
                    .map(ToString::to_string)?;
                let settings = Self::enrich_mission_dynamics_settings(
                    payload,
                    &plugin_name,
                    item.get("dynSettings").cloned().unwrap_or(Value::Null),
                );
                let modes = Self::parse_mode_descriptors(settings.get("modeSettings"));

                Some(PluginBinding {
                    plugin_name,
                    plugin_kind: PluginKind::Dynamics,
                    plugin_keyword: item
                        .get("dynKeyword")
                        .and_then(Value::as_str)
                        .map(ToString::to_string),
                    is_default: item
                        .get("dynAsDefault")
                        .and_then(Value::as_bool)
                        .unwrap_or(false),
                    settings,
                    modes,
                })
            })
            .collect()
    }

    fn extract_runtime_scheduler_bindings(payload: &Value) -> Vec<PluginBinding> {
        payload
            .get("rSchedulers")
            .and_then(Value::as_array)
            .into_iter()
            .flatten()
            .filter_map(|item| {
                let plugin_name = Self::resolve_plugin_name(
                    item,
                    &["rSchedulerPluginName", "schedulerPluginName", "pluginName"],
                    None,
                )?;
                let settings = Self::resolve_settings(
                    item,
                    &["rSchedulerSettings", "schedulerSettings", "settings"],
                );

                Some(PluginBinding {
                    plugin_name,
                    plugin_kind: PluginKind::RuntimeScheduler,
                    plugin_keyword: Self::resolve_optional_string(
                        item,
                        &["rSchedulerKeyword", "schedulerKeyword", "keyword"],
                    ),
                    is_default: Self::resolve_optional_bool(
                        item,
                        &["rSchedulerAsDefault", "schedulerAsDefault", "asDefault"],
                    )
                    .unwrap_or(false),
                    modes: Self::parse_mode_descriptors(
                        item.get("modeSettings")
                            .or_else(|| settings.get("modeSettings")),
                    ),
                    settings,
                })
            })
            .collect()
    }

    fn extract_path_planner_bindings(payload: &Value) -> Vec<PluginBinding> {
        let mut grouped_waypoints: BTreeMap<String, Vec<Value>> = BTreeMap::new();

        if let Some(waypoints) = payload.get("waypoints").and_then(Value::as_array) {
            for waypoint in waypoints {
                if let Some(planner) = waypoint
                    .get("wpsPathPlanner")
                    .and_then(Value::as_str)
                    .filter(|value| !value.is_empty())
                {
                    grouped_waypoints
                        .entry(planner.to_string())
                        .or_default()
                        .push(waypoint.clone());
                }
            }
        }

        grouped_waypoints
            .into_iter()
            .map(|(plugin_name, waypoints)| PluginBinding {
                plugin_name,
                plugin_kind: PluginKind::PathPlanner,
                plugin_keyword: Some("waypoint-path-planner".to_string()),
                is_default: true,
                settings: json!({ "waypoints": waypoints }),
                modes: Vec::new(),
            })
            .collect()
    }

    fn extract_var_decorator_bindings(payload: &Value) -> Vec<PluginBinding> {
        payload
            .get("vardefs")
            .and_then(Value::as_array)
            .into_iter()
            .flatten()
            .filter_map(|item| {
                let plugin_name = item
                    .get("varDecorator")
                    .and_then(Value::as_str)
                    .filter(|value| !value.is_empty())?;

                Some(PluginBinding {
                    plugin_name: plugin_name.to_string(),
                    plugin_kind: PluginKind::VarDecorator,
                    plugin_keyword: item
                        .get("varKeyword")
                        .and_then(Value::as_str)
                        .map(ToString::to_string),
                    is_default: false,
                    settings: item
                        .get("varDecoratorSettings")
                        .cloned()
                        .unwrap_or_else(|| json!({})),
                    modes: Vec::new(),
                })
            })
            .collect()
    }

    fn extract_propagator_bindings(payload: &Value) -> Vec<PluginBinding> {
        let mut bindings = Vec::new();
        let mut ordinal = 0usize;

        for key in [
            "propagators",
            "propagatorPlugins",
            "propagatorStack",
            "propagatorConfigs",
        ] {
            if let Some(items) = payload.get(key).and_then(Value::as_array) {
                for item in items {
                    ordinal += 1;
                    let configured_plugin_name = Self::resolve_optional_string(
                        item,
                        &[
                            "propagatorPluginName",
                            "propPluginName",
                            "pluginName",
                            "propagatorName",
                        ],
                    );
                    let settings = Self::support_plugin_settings(
                        item,
                        &["propagatorSettings", "propSettings", "settings", "config"],
                        configured_plugin_name.as_deref(),
                        key,
                    );

                    let plugin_name =
                        Self::resolve_propagator_plugin_name(configured_plugin_name.as_deref());
                    bindings.push(PluginBinding {
                        plugin_name,
                        plugin_kind: PluginKind::Propagator,
                        plugin_keyword: Self::resolve_optional_string(
                            item,
                            &["propagatorKeyword", "propKeyword", "keyword", "name", "id"],
                        )
                        .or_else(|| configured_plugin_name.clone())
                        .or_else(|| Some(format!("propagator-{ordinal}"))),
                        is_default: Self::resolve_optional_bool(
                            item,
                            &[
                                "propagatorAsDefault",
                                "propAsDefault",
                                "asDefault",
                                "default",
                            ],
                        )
                        .unwrap_or(true),
                        settings,
                        modes: Vec::new(),
                    });
                }
            }
        }

        bindings
    }

    fn extract_sensor_cluster_bindings(payload: &Value) -> Vec<PluginBinding> {
        let mut bindings = Vec::new();
        let mut ordinal = 0usize;

        for key in [
            "sensorClusters",
            "sensorClusterPlugins",
            "sensingClusters",
            "sensorClusterConfigs",
        ] {
            if let Some(items) = payload.get(key).and_then(Value::as_array) {
                for item in items {
                    ordinal += 1;
                    let configured_plugin_name = Self::resolve_optional_string(
                        item,
                        &[
                            "sensorClusterPluginName",
                            "sensorPluginName",
                            "pluginName",
                            "sensorClusterName",
                        ],
                    );
                    let settings = Self::support_plugin_settings(
                        item,
                        &[
                            "sensorClusterSettings",
                            "sensorSettings",
                            "settings",
                            "config",
                        ],
                        configured_plugin_name.as_deref(),
                        key,
                    );

                    let plugin_name =
                        Self::resolve_sensor_cluster_plugin_name(configured_plugin_name.as_deref());
                    bindings.push(PluginBinding {
                        plugin_name,
                        plugin_kind: PluginKind::SensorCluster,
                        plugin_keyword: Self::resolve_optional_string(
                            item,
                            &[
                                "sensorClusterKeyword",
                                "sensorKeyword",
                                "keyword",
                                "name",
                                "id",
                            ],
                        )
                        .or_else(|| configured_plugin_name.clone())
                        .or_else(|| Some(format!("sensor-cluster-{ordinal}"))),
                        is_default: Self::resolve_optional_bool(
                            item,
                            &[
                                "sensorClusterAsDefault",
                                "sensorAsDefault",
                                "asDefault",
                                "default",
                            ],
                        )
                        .unwrap_or(true),
                        settings,
                        modes: Vec::new(),
                    });
                }
            }
        }

        for (plugin_name, payload_sensors) in Self::extract_payload_sensor_configs(payload) {
            bindings.push(PluginBinding {
                plugin_name,
                plugin_kind: PluginKind::SensorCluster,
                plugin_keyword: Some("payload-sensors".to_string()),
                is_default: true,
                settings: json!({
                    "source": "payload",
                    "sensors": payload_sensors,
                }),
                modes: Vec::new(),
            });
        }

        bindings
    }

    fn derive_scheduler_binding(bindings: &[PluginBinding]) -> Option<PluginBinding> {
        let modes: Vec<_> = bindings
            .iter()
            .filter(|binding| binding.plugin_kind == PluginKind::Dynamics)
            .flat_map(|binding| binding.modes.clone())
            .collect();

        if modes.is_empty() {
            return None;
        }

        Some(PluginBinding {
            plugin_name: "iagnt_rscheduler_mode_dispatch".to_string(),
            plugin_kind: PluginKind::RuntimeScheduler,
            plugin_keyword: Some("mode-dispatch".to_string()),
            is_default: true,
            settings: json!({
                "derivedFrom": "missionableDynamics",
            }),
            modes,
        })
    }

    fn parse_mode_descriptors(value: Option<&Value>) -> Vec<PluginModeDescriptor> {
        value
            .and_then(Value::as_array)
            .into_iter()
            .flatten()
            .map(|mode| PluginModeDescriptor {
                mode_index: mode
                    .get("modeIndex")
                    .and_then(Value::as_i64)
                    .unwrap_or_default() as i32,
                mode_name: mode
                    .get("modeName")
                    .and_then(Value::as_str)
                    .map(ToString::to_string),
                mode_name_i18n: mode
                    .get("modeNameI18n")
                    .and_then(Value::as_str)
                    .map(ToString::to_string),
                mode_keyword: mode
                    .get("modeKeyword")
                    .and_then(Value::as_str)
                    .map(ToString::to_string),
                mode_param_type: mode
                    .get("modeParamType")
                    .and_then(Value::as_str)
                    .map(ToString::to_string),
            })
            .collect()
    }

    fn parse_dyn_set_mode_script(script: &str) -> Option<Value> {
        let start = script.find("dyn_set_mode(")?;
        let args_start = start + "dyn_set_mode(".len();
        let args_end = script[args_start..].rfind(')')? + args_start;
        let args = script[args_start..args_end].trim();
        let items = Self::split_top_level_args(args);
        if items.len() < 4 {
            return None;
        }

        let dynamics_keyword = Self::strip_wrapped_quotes(&items[1])?;
        let mode_index = items[2].trim().parse::<i32>().ok()?;
        let (param_order, force) = if items.len() >= 5 {
            (
                Self::parse_param_order(&items[3]),
                Self::parse_bool_literal(&items[4]).unwrap_or(true),
            )
        } else if let Some(force) = Self::parse_bool_literal(&items[3]) {
            (Vec::new(), force)
        } else {
            (Self::parse_param_order(&items[3]), true)
        };

        Some(json!({
            "dynamicsKeyword": dynamics_keyword,
            "modeIndex": mode_index,
            "paramOrder": param_order,
            "force": force,
        }))
    }

    fn split_top_level_args(input: &str) -> Vec<String> {
        let mut parts = Vec::new();
        let mut current = String::new();
        let mut paren_depth = 0i32;
        let mut bracket_depth = 0i32;
        let mut in_quotes = false;
        let mut previous_char = '\0';

        for ch in input.chars() {
            match ch {
                '"' if previous_char != '\\' => {
                    in_quotes = !in_quotes;
                    current.push(ch);
                }
                '(' if !in_quotes => {
                    paren_depth += 1;
                    current.push(ch);
                }
                ')' if !in_quotes => {
                    paren_depth -= 1;
                    current.push(ch);
                }
                '[' if !in_quotes => {
                    bracket_depth += 1;
                    current.push(ch);
                }
                ']' if !in_quotes => {
                    bracket_depth -= 1;
                    current.push(ch);
                }
                ',' if !in_quotes && paren_depth == 0 && bracket_depth == 0 => {
                    parts.push(current.trim().to_string());
                    current.clear();
                }
                _ => current.push(ch),
            }

            previous_char = ch;
        }

        if !current.trim().is_empty() {
            parts.push(current.trim().to_string());
        }

        parts
    }

    fn parse_param_order(expression: &str) -> Vec<String> {
        let Some(start) = expression.find('[') else {
            return Vec::new();
        };
        let Some(end) = expression.rfind(']') else {
            return Vec::new();
        };
        if end <= start {
            return Vec::new();
        }

        Self::split_top_level_args(&expression[start + 1..end])
            .into_iter()
            .map(|item| item.trim().to_string())
            .filter(|item| !item.is_empty())
            .collect()
    }

    pub(crate) fn parse_bool_literal(value: &str) -> Option<bool> {
        match value.trim() {
            "true" => Some(true),
            "false" => Some(false),
            _ => None,
        }
    }

    fn strip_wrapped_quotes(value: &str) -> Option<String> {
        let trimmed = value.trim();
        if trimmed.len() < 2 {
            return None;
        }
        if trimmed.starts_with('"') && trimmed.ends_with('"') {
            Some(trimmed[1..trimmed.len() - 1].to_string())
        } else {
            Some(trimmed.to_string())
        }
    }

    fn extract_action_default_params(item: &Value) -> Value {
        let mut params = serde_json::Map::new();

        for vardef in item
            .get("vardefs")
            .and_then(Value::as_array)
            .into_iter()
            .flatten()
        {
            let Some(var_keyword) = vardef.get("varKeyword").and_then(Value::as_str) else {
                continue;
            };
            let default_value = vardef
                .get("varDefault")
                .and_then(Value::as_array)
                .map(|values| match values.as_slice() {
                    [] => Value::Null,
                    [single] => Self::normalize_action_value(single.clone()),
                    many => Value::Array(
                        many.iter()
                            .cloned()
                            .map(Self::normalize_action_value)
                            .collect(),
                    ),
                })
                .unwrap_or(Value::Null);
            params.insert(var_keyword.to_string(), default_value);
        }

        Value::Object(params)
    }

    pub(crate) fn build_plugin_command(
        bindings: &AgentPluginSet,
        action: &ActionTemplate,
        parameter: &PoiCommandParameter,
    ) -> PluginCommand {
        PluginCommand {
            plugin_name: action
                .dynamics_keyword
                .as_ref()
                .and_then(|keyword| Self::resolve_target_plugin_name(bindings, keyword)),
            mode_index: action.mode_index,
            mode_keyword: Self::resolve_mode_keyword(bindings, action),
            params: Self::build_action_params(action, &parameter.axn_vars),
            force: action.force,
        }
    }

    fn build_action_params(action: &ActionTemplate, axn_vars: &[String]) -> Value {
        let mut params = match action.default_params.clone() {
            Value::Object(map) => map,
            _ => serde_json::Map::new(),
        };
        let single_default_param = (params.len() == 1 && axn_vars.len() == 1)
            .then(|| params.keys().next().cloned())
            .flatten();

        for raw in axn_vars {
            if let Ok(value) = serde_json::from_str::<Value>(raw) {
                match Self::normalize_action_value(value) {
                    Value::Object(map) => {
                        for (key, value) in map {
                            params.insert(key, value);
                        }
                    }
                    value => {
                        if let Some(key) = action
                            .param_order
                            .first()
                            .cloned()
                            .or_else(|| single_default_param.clone())
                        {
                            params.insert(key, value);
                        } else {
                            params.insert(format!("raw_{}", params.len()), value);
                        }
                    }
                }
            } else {
                if let Some(key) = action
                    .param_order
                    .first()
                    .cloned()
                    .or_else(|| single_default_param.clone())
                {
                    params.insert(key, json!(raw));
                } else {
                    params.insert(format!("raw_{}", params.len()), json!(raw));
                }
            }
        }

        let ordered_values = action
            .param_order
            .iter()
            .filter_map(|key| params.get(key).cloned())
            .collect::<Vec<_>>();

        params.insert("__axnKeyword".to_string(), json!(action.action_keyword));
        params.insert("__scriptId".to_string(), json!(action.script_id));
        params.insert("__rawScript".to_string(), json!(action.raw_script));
        params.insert("__actionName".to_string(), json!(action.action_name));
        if !action.param_order.is_empty() {
            params.insert("__paramOrder".to_string(), json!(action.param_order));
            params.insert("__orderedValues".to_string(), Value::Array(ordered_values));
        }

        Value::Object(params)
    }

    fn normalize_action_value(value: Value) -> Value {
        match value {
            Value::Array(items) => Value::Array(
                items
                    .into_iter()
                    .map(Self::normalize_action_value)
                    .collect(),
            ),
            Value::Object(map) => Value::Object(
                map.into_iter()
                    .map(|(key, value)| (key, Self::normalize_action_value(value)))
                    .collect(),
            ),
            Value::String(text) => Self::coerce_scalar_string(&text),
            other => other,
        }
    }

    fn coerce_scalar_string(text: &str) -> Value {
        let trimmed = text.trim();
        if trimmed.is_empty() {
            return Value::String(text.to_string());
        }
        if (trimmed.starts_with('{') && trimmed.ends_with('}'))
            || (trimmed.starts_with('[') && trimmed.ends_with(']'))
        {
            if let Ok(value) = serde_json::from_str::<Value>(trimmed) {
                return Self::normalize_action_value(value);
            }
        }
        if let Some(value) = Self::parse_bool_literal(trimmed) {
            return Value::Bool(value);
        }
        if let Ok(value) = trimmed.parse::<i64>() {
            return json!(value);
        }
        if let Ok(value) = trimmed.parse::<f64>() {
            return json!(value);
        }

        Value::String(text.to_string())
    }

    fn resolve_target_plugin_name(
        bindings: &AgentPluginSet,
        dynamics_keyword: &str,
    ) -> Option<String> {
        bindings
            .bindings
            .iter()
            .find(|binding| {
                binding.plugin_kind == PluginKind::Dynamics
                    && binding.plugin_keyword.as_deref() == Some(dynamics_keyword)
            })
            .map(|binding| binding.plugin_name.clone())
    }

    fn resolve_mode_keyword(bindings: &AgentPluginSet, action: &ActionTemplate) -> Option<String> {
        if let Some(mode_index) = action.mode_index {
            if let Some(mode_keyword) = bindings
                .bindings
                .iter()
                .flat_map(|binding| binding.modes.iter())
                .find(|mode| mode.mode_index == mode_index)
                .and_then(|mode| mode.mode_keyword.clone().or_else(|| mode.mode_name.clone()))
            {
                return Some(mode_keyword);
            }
        }

        Some(action.action_keyword.clone())
    }

    pub(crate) fn select_binding_indexes_for_action(
        bindings: &AgentPluginSet,
        action: &ActionTemplate,
    ) -> Vec<usize> {
        let mut indexes = Vec::new();

        let scheduler_indexes = bindings
            .bindings
            .iter()
            .enumerate()
            .filter(|(_, binding)| binding.plugin_kind == PluginKind::RuntimeScheduler)
            .map(|(index, _)| index)
            .collect::<Vec<_>>();
        indexes.extend(scheduler_indexes);

        let mut dynamics_indexes = bindings
            .bindings
            .iter()
            .enumerate()
            .filter(|(_, binding)| {
                binding.plugin_kind == PluginKind::Dynamics
                    && match action.dynamics_keyword.as_deref() {
                        Some(keyword) => binding.plugin_keyword.as_deref() == Some(keyword),
                        None => binding.is_default,
                    }
            })
            .map(|(index, _)| index)
            .collect::<Vec<_>>();

        if dynamics_indexes.is_empty() {
            dynamics_indexes.extend(
                bindings
                    .bindings
                    .iter()
                    .enumerate()
                    .filter(|(_, binding)| binding.plugin_kind == PluginKind::Dynamics)
                    .map(|(index, _)| index),
            );
        }

        indexes.extend(dynamics_indexes);

        if indexes.is_empty() {
            indexes.extend(
                bindings
                    .default_binding_entries()
                    .into_iter()
                    .map(|(index, _)| index),
            );
        }

        indexes.sort_unstable();
        indexes.dedup();
        indexes
    }

    pub(crate) fn rebuild_runtime_catalogs(state: &mut SimulationState) {
        let mut runtime_entity_catalog = EntityCatalog::default();
        let mut timeline_catalog = BTreeMap::new();

        for pattern in state.runtime_pattern_catalog.values() {
            for agent in &pattern.pattern_agents {
                let design_payload = state
                    .entity_catalog
                    .entities
                    .iter()
                    .find(|entity| {
                        agent
                            .agent_key
                            .as_deref()
                            .is_some_and(|agent_key| entity.entity_kind == agent_key)
                            || agent.agent_entity_id.as_deref().is_some_and(|entity_id| {
                                !entity_id.is_empty() && entity.entity_id == entity_id
                            })
                    })
                    .map(|entity| &entity.payload);
                runtime_entity_catalog.upsert(EntityRecord {
                    entity_id: agent.agent_id.clone(),
                    entity_kind: agent
                        .agent_key
                        .clone()
                        .unwrap_or_else(|| "runtime-agent".to_string()),
                    payload: merge_design_and_runtime_payload(design_payload, &agent.payload),
                });
            }

            for timeline in &pattern.timelines {
                timeline_catalog.insert(timeline.time_event_agent_id.clone(), timeline.clone());
            }
        }

        state.runtime_entity_catalog = runtime_entity_catalog;
        state.timeline_catalog = timeline_catalog;
    }

    pub(crate) fn rebuild_runtime_action_catalogs(state: &mut SimulationState) {
        let mut runtime_action_catalog = BTreeMap::new();

        for entity in &state.runtime_entity_catalog.entities {
            if let Some(template) = state
                .design_action_catalog
                .get(&entity.entity_kind)
                .cloned()
            {
                runtime_action_catalog.insert(entity.entity_id.clone(), template);
            }
        }

        state.runtime_action_catalog = runtime_action_catalog;
    }

    pub(crate) fn rebuild_runtime_plugin_catalogs(state: &mut SimulationState) {
        let mut runtime_plugin_catalog = BTreeMap::new();
        let mut runtime_plugin_states = BTreeMap::new();

        for entity in &state.runtime_entity_catalog.entities {
            if let Some(template) = state
                .design_plugin_catalog
                .get(&entity.entity_kind)
                .cloned()
            {
                let initialized_states = match state.dynamics_host.initialize_bindings(&template) {
                    Ok(states) => states,
                    Err(error) => {
                        let mut states = BTreeMap::new();
                        states.insert(
                            "__init_error__".to_string(),
                            json!({ "error": error.to_string() }),
                        );
                        states
                    }
                };

                runtime_plugin_states.insert(entity.entity_id.clone(), initialized_states);
                runtime_plugin_catalog.insert(entity.entity_id.clone(), template);
            }
        }

        state.runtime_plugin_catalog = runtime_plugin_catalog;
        state.runtime_plugin_states = runtime_plugin_states;
    }

    fn resolve_plugin_name(
        item: &Value,
        candidate_keys: &[&str],
        fallback: Option<&str>,
    ) -> Option<String> {
        candidate_keys
            .iter()
            .find_map(|key| item.get(*key).and_then(Value::as_str))
            .map(ToString::to_string)
            .or_else(|| fallback.map(ToString::to_string))
    }

    fn enrich_mission_dynamics_settings(
        payload: &Value,
        plugin_name: &str,
        settings: Value,
    ) -> Value {
        if plugin_name != "iagnt_dynamics_linear_trajectory" {
            return settings;
        }

        let mut object = match settings {
            Value::Object(object) => object,
            Value::Null => Map::new(),
            other => {
                let mut object = Map::new();
                object.insert("rawDynSettings".to_string(), other);
                object
            }
        };

        if !object.contains_key("waypoints") {
            if let Some(waypoints) = payload.get("waypoints").cloned() {
                object.insert("waypoints".to_string(), waypoints);
            }
        }
        if !object.contains_key("agentKeyword") {
            if let Some(agent_keyword) = payload.get("agentKeyword").cloned() {
                object.insert("agentKeyword".to_string(), agent_keyword);
            }
        }
        if !object.contains_key("agentType") {
            if let Some(agent_type) = payload.get("agentType").cloned() {
                object.insert("agentType".to_string(), agent_type);
            }
        }

        Value::Object(object)
    }

    fn resolve_settings(item: &Value, candidate_keys: &[&str]) -> Value {
        candidate_keys
            .iter()
            .find_map(|key| item.get(*key).cloned())
            .unwrap_or_else(|| item.clone())
    }

    fn support_plugin_settings(
        item: &Value,
        candidate_keys: &[&str],
        configured_plugin_name: Option<&str>,
        source: &str,
    ) -> Value {
        let mut object = match Self::resolve_settings(item, candidate_keys) {
            Value::Object(object) => object,
            Value::Null => Map::new(),
            other => {
                let mut object = Map::new();
                object.insert("value".to_string(), other);
                object
            }
        };

        object.insert("source".to_string(), json!(source));
        if let Some(configured_plugin_name) = configured_plugin_name {
            object.insert(
                "configuredPluginName".to_string(),
                json!(configured_plugin_name),
            );
        }
        object
            .entry("rawConfig".to_string())
            .or_insert_with(|| item.clone());

        Value::Object(object)
    }

    fn extract_payload_sensor_configs(payload: &Value) -> BTreeMap<String, Vec<Value>> {
        let mut sensors: BTreeMap<String, Vec<Value>> = BTreeMap::new();

        if let Some(media) = payload.get("sensingMedias").and_then(Value::as_array) {
            for item in media {
                let plugin_name = Self::sensor_cluster_plugin_name_from_sensor_config(item);
                sensors
                    .entry(plugin_name)
                    .or_default()
                    .push(Self::normalize_sensor_config(item, "sensingMedias"));
            }
        }

        if let Some(fields) = payload.get("fldmds").and_then(Value::as_array) {
            for field in fields {
                if let Some(medias) = field.get("smds").and_then(Value::as_array) {
                    for item in medias {
                        let plugin_name = Self::sensor_cluster_plugin_name_from_sensor_config(item);
                        sensors
                            .entry(plugin_name)
                            .or_default()
                            .push(Self::normalize_sensor_config(item, "fldmds"));
                    }
                }
            }
        }

        sensors
    }

    fn sensor_cluster_plugin_name_from_sensor_config(item: &Value) -> String {
        let configured_plugin_name = Self::resolve_optional_string(
            item,
            &[
                "sensorCorePlugin",
                "sensorClusterPluginName",
                "sensorPluginName",
                "pluginName",
            ],
        )
        .or_else(|| {
            item.get("sensorCorePluginSettings")
                .and_then(Value::as_str)
                .and_then(|text| serde_json::from_str::<Value>(text).ok())
                .and_then(|settings| {
                    Self::resolve_optional_string(
                        &settings,
                        &["pluginName", "sensorCorePlugin", "sensorClusterPluginName"],
                    )
                })
        });

        Self::resolve_sensor_cluster_plugin_name(configured_plugin_name.as_deref())
    }

    fn normalize_sensor_config(item: &Value, source: &str) -> Value {
        let mut object = Map::new();
        object.insert("source".to_string(), json!(source));
        if let Some(sensor_id) =
            Self::resolve_optional_string(item, &["sensorId", "sensingMediaId", "fldid", "fieldId"])
        {
            object.insert("sensorId".to_string(), json!(sensor_id));
        }
        if let Some(model_signature) =
            Self::resolve_optional_string(item, &["modsig", "modelSignature", "sensorModel"])
        {
            object.insert("modelSignature".to_string(), json!(model_signature));
        }
        if let Some(plugin_name) = Self::resolve_optional_string(item, &["sensorCorePlugin"]) {
            object.insert("configuredPluginName".to_string(), json!(plugin_name));
        }
        if let Some(radius_meters) =
            Self::extract_optional_f64(item, &["radius_m", "radius", "sensorRadiusM"])
        {
            object.insert("radiusMeters".to_string(), json!(radius_meters));
        }
        if let Some(azimuth_deg) =
            Self::extract_optional_f64(item, &["azimuth", "azimuthDeg", "headingDeg"])
        {
            object.insert("azimuthDeg".to_string(), json!(azimuth_deg));
        }
        if let Some(pitch_deg) = Self::extract_optional_f64(item, &["pitch", "pitchDeg"]) {
            object.insert("pitchDeg".to_string(), json!(pitch_deg));
        }
        object.insert("rawConfig".to_string(), item.clone());

        Value::Object(object)
    }

    fn resolve_propagator_plugin_name(configured_plugin_name: Option<&str>) -> String {
        match configured_plugin_name {
            Some("propagator_fsppgtl_p2p") => "propagator_fsppgtl_p2p".to_string(),
            Some("propagator_fsppgtl_radar") => "propagator_fsppgtl_radar".to_string(),
            _ => GENERIC_PROPAGATOR_PLUGIN.to_string(),
        }
    }

    fn resolve_sensor_cluster_plugin_name(configured_plugin_name: Option<&str>) -> String {
        match configured_plugin_name {
            Some("sensorcluster_direct") => "sensorcluster_direct".to_string(),
            Some("sensorcluster_simple_detection_v1") => {
                "sensorcluster_simple_detection_v1".to_string()
            }
            _ => PAYLOAD_SENSOR_CLUSTER_PLUGIN.to_string(),
        }
    }

    fn resolve_optional_string(item: &Value, candidate_keys: &[&str]) -> Option<String> {
        candidate_keys
            .iter()
            .find_map(|key| item.get(*key).and_then(Value::as_str))
            .map(ToString::to_string)
    }

    fn resolve_optional_bool(item: &Value, candidate_keys: &[&str]) -> Option<bool> {
        candidate_keys
            .iter()
            .find_map(|key| item.get(*key).and_then(Value::as_bool))
    }

    fn extract_optional_f64(item: &Value, candidate_keys: &[&str]) -> Option<f64> {
        candidate_keys.iter().find_map(|key| {
            item.get(*key).and_then(|value| {
                value
                    .as_f64()
                    .or_else(|| value.as_str().and_then(|text| text.trim().parse().ok()))
            })
        })
    }
}

fn merge_design_and_runtime_payload(design: Option<&Value>, runtime: &Value) -> Value {
    let Some(Value::Object(design_object)) = design else {
        return runtime.clone();
    };
    let mut merged = design_object.clone();
    if let Value::Object(runtime_object) = runtime {
        for (key, value) in runtime_object {
            merged.insert(key.clone(), value.clone());
        }
    }
    Value::Object(merged)
}

#[cfg(test)]
mod tests {
    use gaeactor_entity::EntityRecord;
    use serde_json::json;

    use super::*;

    #[test]
    fn linear_trajectory_bindings_inherit_waypoints_from_design_entity() {
        let entity = EntityRecord {
            entity_id: "entity-1".to_string(),
            entity_kind: "entity-kind-1".to_string(),
            payload: json!({
                "agentKeyword": "GenericAirVehicle",
                "agentType": "Instagent",
                "waypoints": [{
                    "wps": [
                        { "wpsCore": [119.0, 24.0, 0.0, 1, 0] },
                        { "wpsCore": [120.0, 25.0, 0.0, 1, 10] }
                    ]
                }],
                "missionableDynamics": [{
                    "dynPluginName": "iagnt_dynamics_linear_trajectory",
                    "dynKeyword": "UAVDynamics",
                    "dynAsDefault": true,
                    "dynSettings": {
                        "speed": 12.0
                    }
                }]
            }),
        };

        let bindings = SharedSimulationRuntime::extract_plugins_from_design_entity(&entity);

        assert_eq!(bindings.bindings.len(), 1);
        assert_eq!(
            bindings.bindings[0].plugin_name,
            "iagnt_dynamics_linear_trajectory"
        );
        assert!(bindings.bindings[0].settings["waypoints"].is_array());
        assert_eq!(
            bindings.bindings[0].settings["agentKeyword"],
            "GenericAirVehicle"
        );
    }

    #[test]
    fn single_parameter_action_vars_accept_bare_json_values() {
        let template = SharedSimulationRuntime::extract_action_template(&json!({
            "scriptId": "action-new-heading",
            "axnKeyword": "NewHeading",
            "axnName": "NewHeading",
            "axnActivated": true,
            "vardefs": [
                { "varKeyword": "params", "varType": "Waypoints" }
            ],
            "axnScript": [
                "Agent.dyn_set_mode(\"ae200_dynamics\", 20, vals);"
            ]
        }))
        .expect("action template should be extracted");

        let params = SharedSimulationRuntime::build_action_params(
            &template,
            &[json!([{ "lon": 119.875, "lat": 30.6928, "hgt": 200 }]).to_string()],
        );

        assert_eq!(params["params"][0]["lon"], json!(119.875));
        assert_eq!(params["params"][0]["lat"], json!(30.6928));
        assert!(params.get("raw_0").is_none());
    }

    #[test]
    fn support_plugin_bindings_are_extracted_from_payload_configs() {
        let entity = EntityRecord {
            entity_id: "entity-1".to_string(),
            entity_kind: "generic-kind".to_string(),
            payload: json!({
                "propagators": [{
                    "pluginName": "legacy-propagator",
                    "keyword": "prop-1",
                    "settings": { "range": 1000.0 }
                }],
                "sensorClusters": [{
                    "pluginName": "legacy-sensor-cluster",
                    "keyword": "cluster-1",
                    "settings": { "mode": "scan" }
                }],
                "sensingMedias": [{
                    "sensingMediaId": "sensor-1",
                    "modsig": "model-1",
                    "radius": 2000.0,
                    "azimuth": 30.0,
                    "pitch": 5.0
                }],
            }),
        };

        let bindings = SharedSimulationRuntime::extract_plugins_from_design_entity(&entity);
        let by_kind = bindings.by_kind();

        assert_eq!(by_kind[&PluginKind::Propagator], 1);
        assert_eq!(by_kind[&PluginKind::SensorCluster], 2);
        let propagator = bindings
            .bindings
            .iter()
            .find(|binding| binding.plugin_kind == PluginKind::Propagator)
            .expect("propagator binding should exist");
        assert_eq!(propagator.plugin_name, GENERIC_PROPAGATOR_PLUGIN);
        assert_eq!(
            propagator.settings["configuredPluginName"],
            "legacy-propagator"
        );

        let payload_sensors = bindings
            .bindings
            .iter()
            .find(|binding| binding.plugin_keyword.as_deref() == Some("payload-sensors"))
            .expect("payload sensor binding should exist");
        assert_eq!(
            payload_sensors.settings["sensors"][0]["sensorId"],
            "sensor-1"
        );
        assert_eq!(
            payload_sensors.settings["sensors"][0]["radiusMeters"],
            2000.0
        );
    }

    #[test]
    fn legacy_sensorcluster_direct_payload_binds_to_concrete_plugin() {
        let entity = EntityRecord {
            entity_id: "entity-1".to_string(),
            entity_kind: "sensor-kind".to_string(),
            payload: json!({
                "fldmds": [{
                    "smds": [{
                        "fldid": "sensor-direct",
                        "modsig": "model-1",
                        "radius": 1000.0,
                        "sensorCorePlugin": "sensorcluster_direct",
                        "sensorCorePluginSettings": "{\"pluginName\":\"sensorcluster_direct\"}"
                    }]
                }]
            }),
        };

        let bindings = SharedSimulationRuntime::extract_plugins_from_design_entity(&entity);

        let direct = bindings
            .bindings
            .iter()
            .find(|binding| binding.plugin_kind == PluginKind::SensorCluster)
            .expect("sensor cluster binding should exist");
        assert_eq!(direct.plugin_name, "sensorcluster_direct");
        assert_eq!(direct.settings["sensors"][0]["sensorId"], "sensor-direct");
        assert_eq!(
            direct.settings["sensors"][0]["configuredPluginName"],
            "sensorcluster_direct"
        );
    }

    #[test]
    fn legacy_propagator_names_bind_to_concrete_plugins() {
        let entity = EntityRecord {
            entity_id: "entity-1".to_string(),
            entity_kind: "propagator-kind".to_string(),
            payload: json!({
                "propagators": [{
                    "pluginName": "propagator_fsppgtl_radar",
                    "keyword": "radar-loss",
                    "settings": { "frequencyHz": 1000000000.0 }
                }]
            }),
        };

        let bindings = SharedSimulationRuntime::extract_plugins_from_design_entity(&entity);

        let propagator = bindings
            .bindings
            .iter()
            .find(|binding| binding.plugin_kind == PluginKind::Propagator)
            .expect("propagator binding should exist");
        assert_eq!(propagator.plugin_name, "propagator_fsppgtl_radar");
        assert_eq!(
            propagator.settings["configuredPluginName"],
            "propagator_fsppgtl_radar"
        );
    }
}
