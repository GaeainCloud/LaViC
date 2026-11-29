use super::shared::GenericDynamicsPlugin;
use super::shared::GenericDynamicsProfile;

pub(crate) fn plugin() -> GenericDynamicsPlugin {
    GenericDynamicsPlugin::new(
        "iagnt_dynamics_afs_brawler",
        "AFS Brawler",
        &["AFSBrawlerMover", "fixed-wing"],
        &["mode-catalog", "heading-change", "route-following"],
        GenericDynamicsProfile::AirMover,
    )
}
