use serde_json::Value;

#[derive(Debug, Clone, Default)]
pub(crate) struct ActionTemplate {
    pub(crate) script_id: Option<String>,
    pub(crate) action_keyword: String,
    pub(crate) action_name: Option<String>,
    pub(crate) action_type_ooda: Option<String>,
    pub(crate) dynamics_keyword: Option<String>,
    pub(crate) mode_index: Option<i32>,
    pub(crate) force: bool,
    pub(crate) param_order: Vec<String>,
    pub(crate) default_params: Value,
    pub(crate) raw_script: Vec<String>,
}
