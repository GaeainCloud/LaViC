mod config;
mod fire_spread;
mod plugin;

pub use config::FireSpreadConfig;
pub use fire_spread::FireSpreadModel;
pub use plugin::PropagationPlugin;

#[cfg(test)]
mod tests;
