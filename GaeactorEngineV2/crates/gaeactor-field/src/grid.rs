use serde::{Deserialize, Serialize};

#[derive(Debug, Clone, Serialize, Deserialize, Default)]
pub struct TileGridConfig {
    pub width: u32,
    pub height: u32,
    pub cell_size_meters: f64,
}
