use crate::{FireSpreadConfig, FireSpreadModel, PropagationPlugin};

#[test]
fn fire_spread_model_exposes_plugin_name() {
    let model = FireSpreadModel::new(FireSpreadConfig {
        base_spread_rate: 1.2,
        wind_weight: 0.5,
        slope_weight: 0.3,
        moisture_penalty: 0.1,
    });

    assert_eq!(model.name(), "fire-spread");
    assert_eq!(model.config.base_spread_rate, 1.2);
}
