pub trait PropagationPlugin: Send + Sync {
    fn name(&self) -> &'static str;
}
