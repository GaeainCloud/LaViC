use serde::{Deserialize, Serialize};

#[derive(Debug, Clone, Serialize, Deserialize, Default)]
pub struct FireSpreadConfig {
    pub base_spread_rate: f64,
    pub wind_weight: f64,
    pub slope_weight: f64,
    pub moisture_penalty: f64,
}
