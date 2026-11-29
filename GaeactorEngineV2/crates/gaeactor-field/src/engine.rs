use crate::FieldLayerKind;

#[derive(Debug, Default)]
pub struct FieldEngine {
    pub active_layers: Vec<FieldLayerKind>,
}

impl FieldEngine {
    pub fn register_layer(&mut self, layer: FieldLayerKind) {
        if !self.active_layers.contains(&layer) {
            self.active_layers.push(layer);
        }
    }

    pub fn has_layer(&self, layer: FieldLayerKind) -> bool {
        self.active_layers.contains(&layer)
    }

    pub fn active_layer_count(&self) -> usize {
        self.active_layers.len()
    }
}
