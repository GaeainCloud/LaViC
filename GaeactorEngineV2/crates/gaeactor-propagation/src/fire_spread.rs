use crate::{FireSpreadConfig, PropagationPlugin};

#[derive(Debug, Default)]
pub struct FireSpreadModel {
    pub config: FireSpreadConfig,
}

impl FireSpreadModel {
    pub fn new(config: FireSpreadConfig) -> Self {
        Self { config }
    }
}

impl PropagationPlugin for FireSpreadModel {
    fn name(&self) -> &'static str {
        "fire-spread"
    }
}
