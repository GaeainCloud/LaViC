use std::collections::{BTreeMap, BTreeSet};

use h3o::{CellIndex, LatLng, Resolution};

const MAX_SENSOR_DISK_K: u32 = 128;

#[derive(Debug, Clone, PartialEq)]
pub struct SignalObservation {
    pub usage: u8,
    pub frequency_hz: f64,
    pub tx_power_watts: f64,
    pub path_loss_db: f64,
    pub received_power_watts: f64,
    pub min_received_power_watts: f64,
    pub propagator_model: u32,
    pub suppressed: bool,
    pub jam_to_signal_db: Option<f64>,
}

#[derive(Debug, Clone, PartialEq)]
pub struct SpatialObservation {
    pub entity_lng: f64,
    pub entity_lat: f64,
    pub sensor_lng: f64,
    pub sensor_lat: f64,
    pub range_km: f64,
    pub bearing_deg: f64,
    pub signal: Option<SignalObservation>,
}

#[derive(Debug, Clone, PartialEq)]
pub struct SpatialEvent {
    pub event_type: String,
    pub entity_id: String,
    pub sensor_id: String,
    pub observation: Option<SpatialObservation>,
    pub previous_observation: Option<SpatialObservation>,
}

#[derive(Debug, Clone, PartialEq)]
pub struct SpatialPointSnapshot {
    pub lng: f64,
    pub lat: f64,
}

#[derive(Debug, Clone, PartialEq)]
pub struct SpatialCellSnapshot {
    pub cell_id: u64,
    pub cell_hex: String,
    pub center_lng: f64,
    pub center_lat: f64,
    pub boundary: Vec<SpatialPointSnapshot>,
    pub entities: Vec<String>,
    pub sensors: Vec<String>,
    pub observation_count: usize,
}

#[derive(Debug, Clone, PartialEq)]
pub struct SpatialEntitySnapshot {
    pub entity_id: String,
    pub cell_id: u64,
    pub lng: f64,
    pub lat: f64,
}

#[derive(Debug, Clone, PartialEq)]
pub struct SpatialSensorSnapshot {
    pub sensor_id: String,
    pub owner_entity_id: String,
    pub center_lng: f64,
    pub center_lat: f64,
    pub radius_km: f64,
    pub usage: u8,
    pub frequency_hz: f64,
    pub bandwidth_hz: f64,
    pub tx_power_watts: f64,
    pub min_received_power_watts: f64,
    pub propagator_model: u32,
    pub full_scan: bool,
    pub indexed_cell_count: usize,
}

#[derive(Debug, Clone, PartialEq)]
pub struct SpatialObservationSnapshot {
    pub entity_id: String,
    pub sensor_id: String,
    pub entity_cell_id: Option<u64>,
    pub sensor_cell_id: Option<u64>,
    pub observation: SpatialObservation,
}

#[derive(Debug, Clone, PartialEq)]
pub struct SpatialIndexSnapshot {
    pub resolution: u8,
    pub edge_length_km: f64,
    pub cells: Vec<SpatialCellSnapshot>,
    pub entities: Vec<SpatialEntitySnapshot>,
    pub sensors: Vec<SpatialSensorSnapshot>,
    pub observations: Vec<SpatialObservationSnapshot>,
}

#[derive(Debug, Clone)]
pub struct SensorRegistration {
    pub id: String,
    pub owner_entity_id: String,
    pub center_lng: f64,
    pub center_lat: f64,
    pub radius_km: f64,
    pub usage: u8,
    pub frequency_hz: f64,
    pub bandwidth_hz: f64,
    pub tx_power_watts: f64,
    pub min_received_power_watts: f64,
    pub propagator_model: u32,
    pub rcs_square_meters: f64,
    pub full_scan: bool,
}

impl SensorRegistration {
    #[cfg(test)]
    pub fn new(id: impl Into<String>, center_lng: f64, center_lat: f64, radius_km: f64) -> Self {
        Self {
            id: id.into(),
            owner_entity_id: String::new(),
            center_lng,
            center_lat,
            radius_km,
            usage: WAVE_USAGE_DETECTION,
            frequency_hz: 1.0e9,
            bandwidth_hz: 0.0,
            tx_power_watts: 0.0,
            min_received_power_watts: 1.0e-30,
            propagator_model: PROPAGATOR_FSPPGTL_P2P,
            rcs_square_meters: 1.0,
            full_scan: false,
        }
    }
}

#[derive(Debug, Clone)]
struct SensorCoverage {
    owner_entity_id: String,
    center_lng: f64,
    center_lat: f64,
    radius_km: f64,
    usage: u8,
    frequency_hz: f64,
    bandwidth_hz: f64,
    tx_power_watts: f64,
    min_received_power_watts: f64,
    propagator_model: u32,
    rcs_square_meters: f64,
    full_scan: bool,
}

#[derive(Debug, Clone)]
pub struct SpatialIndex {
    cell_entities: BTreeMap<u64, Vec<String>>,
    entity_cell: BTreeMap<String, u64>,
    entity_positions: BTreeMap<String, (f64, f64)>,
    cell_sensors: BTreeMap<u64, Vec<String>>,
    sensor_cells: BTreeMap<String, Vec<u64>>,
    sensor_coverages: BTreeMap<String, SensorCoverage>,
    current_observations: BTreeMap<(String, String), SpatialObservation>,
    resolution: Resolution,
}

impl Default for SpatialIndex {
    fn default() -> Self {
        Self::new()
    }
}

impl SpatialIndex {
    pub fn new() -> Self {
        Self {
            cell_entities: BTreeMap::new(),
            entity_cell: BTreeMap::new(),
            entity_positions: BTreeMap::new(),
            cell_sensors: BTreeMap::new(),
            sensor_cells: BTreeMap::new(),
            sensor_coverages: BTreeMap::new(),
            current_observations: BTreeMap::new(),
            resolution: Resolution::Five,
        }
    }

    pub fn clear_sensors(&mut self) {
        self.cell_sensors.clear();
        self.sensor_cells.clear();
        self.sensor_coverages.clear();
    }

    pub fn clear_entities(&mut self) {
        self.cell_entities.clear();
        self.entity_cell.clear();
        self.entity_positions.clear();
    }

    pub fn update_entity(&mut self, id: &str, lng: f64, lat: f64) {
        let Some(cell) = cell_for_position(lng, lat, self.resolution) else {
            return;
        };
        let cell_key = u64::from(cell);
        if let Some(previous_cell) = self.entity_cell.insert(id.to_string(), cell_key) {
            if let Some(entities) = self.cell_entities.get_mut(&previous_cell) {
                entities.retain(|entity| entity != id);
            }
        }
        self.cell_entities
            .entry(cell_key)
            .or_default()
            .push(id.to_string());
        self.entity_positions.insert(id.to_string(), (lng, lat));
    }

    #[cfg(test)]
    pub fn register_sensor(&mut self, id: &str, center_lng: f64, center_lat: f64, radius_km: f64) {
        self.register_sensor_with_config(SensorRegistration::new(
            id, center_lng, center_lat, radius_km,
        ));
    }

    pub fn register_sensor_with_config(&mut self, registration: SensorRegistration) {
        let coverage_cells = sensor_coverage_cells(
            registration.center_lng,
            registration.center_lat,
            registration.radius_km,
            self.resolution,
        );
        let full_scan = registration.full_scan || coverage_cells.is_none();
        let cells = coverage_cells.unwrap_or_default();
        for cell in &cells {
            self.cell_sensors
                .entry(*cell)
                .or_default()
                .push(registration.id.clone());
        }
        self.sensor_cells.insert(registration.id.clone(), cells);
        self.sensor_coverages.insert(
            registration.id,
            SensorCoverage {
                owner_entity_id: registration.owner_entity_id,
                center_lng: registration.center_lng,
                center_lat: registration.center_lat,
                radius_km: registration.radius_km,
                usage: registration.usage,
                frequency_hz: sanitize_frequency_hz(registration.frequency_hz),
                bandwidth_hz: registration.bandwidth_hz.max(0.0),
                tx_power_watts: registration.tx_power_watts.max(0.0),
                min_received_power_watts: registration.min_received_power_watts.max(0.0),
                propagator_model: registration.propagator_model,
                rcs_square_meters: registration.rcs_square_meters.max(1.0e-12),
                full_scan,
            },
        );
    }

    pub fn entity_position(&self, id: &str) -> Option<(f64, f64)> {
        self.entity_positions.get(id).copied()
    }

    pub fn sensor_position(&self, id: &str) -> Option<(f64, f64)> {
        self.sensor_coverages
            .get(id)
            .map(|coverage| (coverage.center_lng, coverage.center_lat))
    }

    pub fn snapshot(&self) -> SpatialIndexSnapshot {
        let mut cell_ids = BTreeSet::new();
        let mut cell_sensors = self.cell_sensors.clone();
        for (sensor_id, coverage) in &self.sensor_coverages {
            if let Some(cell) =
                cell_for_position(coverage.center_lng, coverage.center_lat, self.resolution)
            {
                cell_sensors
                    .entry(u64::from(cell))
                    .or_default()
                    .push(sensor_id.clone());
            }
        }
        cell_ids.extend(self.cell_entities.keys().copied());
        cell_ids.extend(cell_sensors.keys().copied());

        let mut observation_counts: BTreeMap<u64, usize> = BTreeMap::new();
        let mut observations = Vec::new();
        for ((entity_id, sensor_id), observation) in &self.current_observations {
            let entity_cell_id = self.entity_cell.get(entity_id).copied();
            let sensor_cell_id = cell_for_position(
                observation.sensor_lng,
                observation.sensor_lat,
                self.resolution,
            )
            .map(u64::from);
            if let Some(cell_id) = entity_cell_id {
                *observation_counts.entry(cell_id).or_default() += 1;
                cell_ids.insert(cell_id);
            }
            if let Some(cell_id) = sensor_cell_id {
                cell_ids.insert(cell_id);
            }
            observations.push(SpatialObservationSnapshot {
                entity_id: entity_id.clone(),
                sensor_id: sensor_id.clone(),
                entity_cell_id,
                sensor_cell_id,
                observation: observation.clone(),
            });
        }

        let cells = cell_ids
            .into_iter()
            .filter_map(|cell_id| {
                let cell = CellIndex::try_from(cell_id).ok()?;
                let center = LatLng::from(cell);
                let mut entities = self
                    .cell_entities
                    .get(&cell_id)
                    .cloned()
                    .unwrap_or_default();
                let mut sensors = cell_sensors.get(&cell_id).cloned().unwrap_or_default();
                entities.sort();
                entities.dedup();
                sensors.sort();
                sensors.dedup();
                Some(SpatialCellSnapshot {
                    cell_id,
                    cell_hex: cell.to_string(),
                    center_lng: center.lng(),
                    center_lat: center.lat(),
                    boundary: cell
                        .boundary()
                        .iter()
                        .map(|point| SpatialPointSnapshot {
                            lng: point.lng(),
                            lat: point.lat(),
                        })
                        .collect(),
                    entities,
                    sensors,
                    observation_count: observation_counts
                        .get(&cell_id)
                        .copied()
                        .unwrap_or_default(),
                })
            })
            .collect();

        let entities = self
            .entity_positions
            .iter()
            .filter_map(|(entity_id, (lng, lat))| {
                self.entity_cell
                    .get(entity_id)
                    .copied()
                    .map(|cell_id| SpatialEntitySnapshot {
                        entity_id: entity_id.clone(),
                        cell_id,
                        lng: *lng,
                        lat: *lat,
                    })
            })
            .collect();

        let sensors = self
            .sensor_coverages
            .iter()
            .map(|(sensor_id, coverage)| SpatialSensorSnapshot {
                sensor_id: sensor_id.clone(),
                owner_entity_id: coverage.owner_entity_id.clone(),
                center_lng: coverage.center_lng,
                center_lat: coverage.center_lat,
                radius_km: coverage.radius_km,
                usage: coverage.usage,
                frequency_hz: coverage.frequency_hz,
                bandwidth_hz: coverage.bandwidth_hz,
                tx_power_watts: coverage.tx_power_watts,
                min_received_power_watts: coverage.min_received_power_watts,
                propagator_model: coverage.propagator_model,
                full_scan: coverage.full_scan,
                indexed_cell_count: self
                    .sensor_cells
                    .get(sensor_id)
                    .map(Vec::len)
                    .unwrap_or_default(),
            })
            .collect();

        SpatialIndexSnapshot {
            resolution: u8::from(self.resolution),
            edge_length_km: self.resolution.edge_length_km(),
            cells,
            entities,
            sensors,
            observations,
        }
    }

    pub fn detect_events(&mut self) -> Vec<SpatialEvent> {
        let mut observations = BTreeMap::new();

        for (sensor_id, sensor) in &self.sensor_coverages {
            if !is_observation_usage(sensor.usage) {
                continue;
            }
            for entity_id in self.candidate_entities_for_sensor(sensor_id, sensor) {
                if entity_id == sensor.owner_entity_id {
                    continue;
                }
                if let Some((lng, lat)) = self.entity_positions.get(&entity_id) {
                    let range_km = haversine_km(*lng, *lat, sensor.center_lng, sensor.center_lat);
                    if range_km <= sensor.radius_km {
                        let signal = self.signal_observation(&entity_id, sensor, range_km);
                        if signal.as_ref().is_some_and(|signal| {
                            !signal.suppressed
                                && signal.received_power_watts < signal.min_received_power_watts
                        }) {
                            continue;
                        }
                        if signal.as_ref().is_some_and(|signal| signal.suppressed) {
                            continue;
                        }
                        observations.insert(
                            (entity_id.clone(), sensor_id.clone()),
                            SpatialObservation {
                                entity_lng: *lng,
                                entity_lat: *lat,
                                sensor_lng: sensor.center_lng,
                                sensor_lat: sensor.center_lat,
                                range_km,
                                bearing_deg: bearing_deg(
                                    sensor.center_lng,
                                    sensor.center_lat,
                                    *lng,
                                    *lat,
                                ),
                                signal,
                            },
                        );
                    }
                }
            }
        }

        let mut events = Vec::new();
        for ((entity_id, sensor_id), observation) in &observations {
            let previous_observation = self
                .current_observations
                .get(&(entity_id.clone(), sensor_id.clone()))
                .cloned();
            events.push(SpatialEvent {
                event_type: if previous_observation.is_some() {
                    "sensor.update".to_string()
                } else {
                    "sensor.add".to_string()
                },
                entity_id: entity_id.clone(),
                sensor_id: sensor_id.clone(),
                observation: Some(observation.clone()),
                previous_observation,
            });
        }
        for ((entity_id, sensor_id), previous_observation) in &self.current_observations {
            if observations.contains_key(&(entity_id.clone(), sensor_id.clone())) {
                continue;
            }
            events.push(SpatialEvent {
                event_type: "sensor.remove".to_string(),
                entity_id: entity_id.clone(),
                sensor_id: sensor_id.clone(),
                observation: None,
                previous_observation: Some(previous_observation.clone()),
            });
        }
        self.current_observations = observations;
        events
    }

    fn candidate_entities_for_sensor(
        &self,
        sensor_id: &str,
        sensor: &SensorCoverage,
    ) -> BTreeSet<String> {
        if sensor.full_scan {
            return self.entity_positions.keys().cloned().collect();
        }

        let mut candidates = BTreeSet::new();
        for cell in self.sensor_cells.get(sensor_id).into_iter().flatten() {
            if let Some(entities) = self.cell_entities.get(cell) {
                candidates.extend(entities.iter().cloned());
            }
        }
        candidates
    }

    fn signal_observation(
        &self,
        entity_id: &str,
        sensor: &SensorCoverage,
        range_km: f64,
    ) -> Option<SignalObservation> {
        if sensor.tx_power_watts <= 0.0 {
            return None;
        }

        let path_loss_db = propagation_loss_db(
            sensor.propagator_model,
            sensor.frequency_hz,
            range_km,
            sensor.rcs_square_meters,
        );
        let received_power_watts = power_after_loss(sensor.tx_power_watts, path_loss_db);
        let (suppressed, jam_to_signal_db) =
            self.suppression_state(entity_id, sensor, received_power_watts);

        Some(SignalObservation {
            usage: sensor.usage,
            frequency_hz: sensor.frequency_hz,
            tx_power_watts: sensor.tx_power_watts,
            path_loss_db,
            received_power_watts,
            min_received_power_watts: sensor.min_received_power_watts,
            propagator_model: sensor.propagator_model,
            suppressed,
            jam_to_signal_db,
        })
    }

    fn suppression_state(
        &self,
        observed_entity_id: &str,
        sensor: &SensorCoverage,
        signal_power_watts: f64,
    ) -> (bool, Option<f64>) {
        if signal_power_watts <= 1.0e-30 {
            return (false, None);
        }

        let mut max_jsr_db: Option<f64> = None;
        for emitter in self.sensor_coverages.values() {
            if !is_countermeasure_usage(emitter.usage) {
                continue;
            }
            if emitter.owner_entity_id == sensor.owner_entity_id {
                continue;
            }
            if emitter.owner_entity_id != observed_entity_id
                && !frequency_overlaps(
                    emitter.frequency_hz,
                    emitter.bandwidth_hz,
                    sensor.frequency_hz,
                    sensor.bandwidth_hz,
                    0.5,
                )
            {
                continue;
            }
            let range_km = haversine_km(
                emitter.center_lng,
                emitter.center_lat,
                sensor.center_lng,
                sensor.center_lat,
            );
            if range_km > emitter.radius_km {
                continue;
            }
            let loss_db = propagation_loss_db(
                emitter.propagator_model,
                emitter.frequency_hz,
                range_km,
                emitter.rcs_square_meters,
            );
            let jam_power_watts = power_after_loss(emitter.tx_power_watts, loss_db);
            if jam_power_watts <= 0.0 {
                continue;
            }
            let jsr_db = 10.0 * (jam_power_watts / signal_power_watts).log10();
            max_jsr_db = Some(max_jsr_db.map_or(jsr_db, |current| current.max(jsr_db)));
        }

        let suppressed = max_jsr_db.is_some_and(|jsr| jsr > 10.0);
        (suppressed, max_jsr_db)
    }
}

pub const WAVE_USAGE_ECHOSENSE: u8 = 0x01;
pub const WAVE_USAGE_INTERFERENCE: u8 = 0x02;
pub const WAVE_USAGE_SUPPRESSOR: u8 = 0x03;
pub const WAVE_USAGE_DETECTION: u8 = 0x08;
pub const WAVE_USAGE_INFRARED: u8 = 0xFF;
pub const PROPAGATOR_FSPPGTL_P2P: u32 = 0;
pub const PROPAGATOR_FSPPGTL_RADAR: u32 = 2;

pub fn propagation_loss_db(
    model: u32,
    frequency_hz: f64,
    distance_km: f64,
    rcs_square_meters: f64,
) -> f64 {
    let frequency_mhz = sanitize_frequency_hz(frequency_hz) / 1.0e6;
    let distance_km = distance_km.max(1.0e-9);
    if model == PROPAGATOR_FSPPGTL_RADAR {
        103.4 + 20.0 * frequency_mhz.log10() + 40.0 * distance_km.log10()
            - 10.0 * rcs_square_meters.max(1.0e-12).log10()
    } else {
        32.45 + 20.0 * frequency_mhz.log10() + 20.0 * distance_km.log10()
    }
}

pub fn power_after_loss(power_watts: f64, loss_db: f64) -> f64 {
    power_watts.max(0.0) * 10.0_f64.powf(loss_db / -10.0)
}

fn sanitize_frequency_hz(frequency_hz: f64) -> f64 {
    if frequency_hz.is_finite() && frequency_hz > 1.0e-10 {
        frequency_hz
    } else {
        1.0e-10
    }
}

fn is_observation_usage(usage: u8) -> bool {
    matches!(
        usage,
        WAVE_USAGE_ECHOSENSE | WAVE_USAGE_DETECTION | WAVE_USAGE_INFRARED
    )
}

fn is_countermeasure_usage(usage: u8) -> bool {
    matches!(usage, WAVE_USAGE_INTERFERENCE | WAVE_USAGE_SUPPRESSOR)
}

fn frequency_overlaps(
    mean_a_hz: f64,
    bandwidth_a_hz: f64,
    mean_b_hz: f64,
    bandwidth_b_hz: f64,
    offset: f64,
) -> bool {
    let offset = if (0.001..=0.999).contains(&offset) {
        offset
    } else {
        0.5
    };
    let half_a = bandwidth_a_hz.max(0.0);
    let half_b = bandwidth_b_hz.max(0.0);
    let min_a = mean_a_hz - half_a;
    let max_a = mean_a_hz + half_a;
    let min_b = mean_b_hz - half_b;
    let max_b = mean_b_hz + half_b;

    if max_a < min_b || max_b < min_a {
        return false;
    }
    if (mean_a_hz - mean_b_hz).abs() <= f64::EPSILON {
        return true;
    }
    if mean_a_hz < mean_b_hz {
        mean_a_hz + half_a * offset >= mean_b_hz - half_b * offset
    } else {
        mean_b_hz + half_b * offset >= mean_a_hz - half_a * offset
    }
}

fn cell_for_position(lng: f64, lat: f64, resolution: Resolution) -> Option<CellIndex> {
    let lat_lng = LatLng::new(lat, lng).ok()?;
    Some(lat_lng.to_cell(resolution))
}

fn sensor_coverage_cells(
    center_lng: f64,
    center_lat: f64,
    radius_km: f64,
    resolution: Resolution,
) -> Option<Vec<u64>> {
    let center_cell = cell_for_position(center_lng, center_lat, resolution)?;
    let edge_length_km = resolution.edge_length_km().max(0.001);
    let disk_k = (radius_km / edge_length_km).ceil() as u32 + 2;
    if disk_k > MAX_SENSOR_DISK_K {
        return None;
    }
    Some(
        center_cell
            .grid_disk::<Vec<_>>(disk_k)
            .into_iter()
            .map(u64::from)
            .collect(),
    )
}

fn haversine_km(lng1: f64, lat1: f64, lng2: f64, lat2: f64) -> f64 {
    let dlat = (lat2 - lat1).to_radians();
    let dlng = (lng2 - lng1).to_radians();
    let lat1 = lat1.to_radians();
    let lat2 = lat2.to_radians();
    let a = (dlat / 2.0).sin().powi(2) + lat1.cos() * lat2.cos() * (dlng / 2.0).sin().powi(2);
    let c = 2.0 * a.sqrt().atan2((1.0 - a).sqrt());
    6371.0 * c
}

fn bearing_deg(from_lng: f64, from_lat: f64, to_lng: f64, to_lat: f64) -> f64 {
    let from_lat = from_lat.to_radians();
    let to_lat = to_lat.to_radians();
    let dlng = (to_lng - from_lng).to_radians();
    let y = dlng.sin() * to_lat.cos();
    let x = from_lat.cos() * to_lat.sin() - from_lat.sin() * to_lat.cos() * dlng.cos();
    (y.atan2(x).to_degrees() + 360.0) % 360.0
}

#[cfg(test)]
mod tests {
    use super::*;

    #[test]
    fn sensor_detection_add_and_remove_events_are_reported() {
        let mut spatial = SpatialIndex::new();
        spatial.register_sensor("radar_1", 121.5, 31.2, 5.0);
        spatial.update_entity("uav_1", 121.51, 31.21);
        let events = spatial.detect_events();
        assert!(events.iter().any(|event| {
            event.event_type == "sensor.add"
                && event.entity_id == "uav_1"
                && event.sensor_id == "radar_1"
        }));

        spatial.update_entity("uav_1", 121.52, 31.21);
        let events = spatial.detect_events();
        assert!(events.iter().any(|event| {
            event.event_type == "sensor.update"
                && event.entity_id == "uav_1"
                && event.sensor_id == "radar_1"
                && event.previous_observation.is_some()
                && event.observation.is_some()
        }));

        spatial.update_entity("uav_1", 122.0, 31.2);
        let events = spatial.detect_events();
        assert!(events.iter().any(|event| {
            event.event_type == "sensor.remove"
                && event.entity_id == "uav_1"
                && event.sensor_id == "radar_1"
                && event.previous_observation.is_some()
                && event.observation.is_none()
        }));
    }

    #[test]
    fn sensor_detection_uses_cell_candidates_before_distance_filtering() {
        let mut spatial = SpatialIndex::new();
        spatial.register_sensor("radar_1", 121.5, 31.2, 5.0);
        spatial.update_entity("near", 121.51, 31.21);
        spatial.update_entity("far", 122.5, 31.2);

        let events = spatial.detect_events();
        assert!(
            events
                .iter()
                .any(|event| event.event_type == "sensor.add" && event.entity_id == "near")
        );
        assert!(!events.iter().any(|event| event.entity_id == "far"));
    }

    #[test]
    fn spatial_snapshot_reports_h3_cells_and_current_observations() {
        let mut spatial = SpatialIndex::new();
        spatial.register_sensor("radar_1", 121.5, 31.2, 5.0);
        spatial.update_entity("target_1", 121.51, 31.21);

        let events = spatial.detect_events();
        assert!(events.iter().any(|event| event.event_type == "sensor.add"));

        let snapshot = spatial.snapshot();

        assert_eq!(snapshot.resolution, 5);
        assert!(snapshot.edge_length_km > 0.0);
        assert_eq!(snapshot.entities.len(), 1);
        assert_eq!(snapshot.sensors.len(), 1);
        assert_eq!(snapshot.observations.len(), 1);
        assert!(snapshot.cells.iter().any(|cell| {
            cell.entities.iter().any(|entity| entity == "target_1") && !cell.boundary.is_empty()
        }));
        assert!(
            snapshot
                .cells
                .iter()
                .any(|cell| cell.sensors.iter().any(|sensor| sensor == "radar_1"))
        );
    }

    #[test]
    fn propagator_loss_filters_observations_below_receiver_threshold() {
        let mut spatial = SpatialIndex::new();
        spatial.update_entity("observer", 121.5, 31.2);
        spatial.update_entity("near", 121.5001, 31.2001);
        spatial.update_entity("far", 121.51, 31.21);
        let mut sensor = SensorRegistration::new("sensor-1", 121.5, 31.2, 20.0);
        sensor.owner_entity_id = "observer".to_string();
        sensor.frequency_hz = 1.0e9;
        sensor.tx_power_watts = 1.0;
        sensor.min_received_power_watts = 1.0e-8;
        spatial.register_sensor_with_config(sensor);

        let events = spatial.detect_events();

        assert!(
            events
                .iter()
                .any(|event| event.event_type == "sensor.add" && event.entity_id == "near")
        );
        assert!(!events.iter().any(|event| event.entity_id == "far"));
        let signal = events
            .iter()
            .find(|event| event.entity_id == "near")
            .and_then(|event| event.observation.as_ref())
            .and_then(|observation| observation.signal.as_ref())
            .expect("near observation should include propagation signal");
        assert!(signal.path_loss_db.is_finite());
        assert!(signal.received_power_watts >= signal.min_received_power_watts);
    }

    #[test]
    fn direct_sensor_cluster_style_suppression_removes_observation() {
        let mut spatial = SpatialIndex::new();
        spatial.update_entity("observer", 121.5, 31.2);
        spatial.update_entity("target", 121.5001, 31.2001);
        spatial.update_entity("jammer", 121.5002, 31.2002);

        let mut sensor = SensorRegistration::new("sensor-1", 121.5, 31.2, 20.0);
        sensor.owner_entity_id = "observer".to_string();
        sensor.frequency_hz = 1.0e9;
        sensor.bandwidth_hz = 10.0e6;
        sensor.tx_power_watts = 1.0;
        sensor.min_received_power_watts = 1.0e-30;
        spatial.register_sensor_with_config(sensor);

        let mut jammer = SensorRegistration::new("jammer-1", 121.5002, 31.2002, 20.0);
        jammer.owner_entity_id = "target".to_string();
        jammer.usage = WAVE_USAGE_SUPPRESSOR;
        jammer.frequency_hz = 1.0e9;
        jammer.bandwidth_hz = 10.0e6;
        jammer.tx_power_watts = 10_000.0;
        spatial.register_sensor_with_config(jammer);

        let events = spatial.detect_events();

        assert!(!events.iter().any(|event| event.entity_id == "target"));
    }
}
