use crate::{FieldEngine, FieldLayerKind};

#[test]
fn field_engine_deduplicates_registered_layers() {
    let mut engine = FieldEngine::default();
    engine.register_layer(FieldLayerKind::Wind);
    engine.register_layer(FieldLayerKind::Wind);
    engine.register_layer(FieldLayerKind::Smoke);

    assert_eq!(engine.active_layer_count(), 2);
    assert!(engine.has_layer(FieldLayerKind::Wind));
    assert!(engine.has_layer(FieldLayerKind::Smoke));
}
