use gaeactor_runtime::SharedSimulationRuntime;

#[derive(Clone)]
pub(crate) struct CompatJavaState {
    pub(crate) runtime: SharedSimulationRuntime,
}
