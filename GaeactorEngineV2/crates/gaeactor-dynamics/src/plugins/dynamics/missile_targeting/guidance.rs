#[derive(Debug, Clone, Copy)]
pub struct ProportionalNavigation {
    pub nav_gain: f64,
}

impl ProportionalNavigation {
    pub const fn new(nav_gain: f64) -> Self {
        Self { nav_gain }
    }

    pub fn compute_lateral_accel(
        &self,
        target_pos: [f64; 3],
        missile_pos: [f64; 3],
        missile_vel: [f64; 3],
        target_vel: [f64; 3],
    ) -> [f64; 3] {
        let los = [
            target_pos[0] - missile_pos[0],
            target_pos[1] - missile_pos[1],
            target_pos[2] - missile_pos[2],
        ];
        let range = norm(los);
        if range < 1e-6 {
            return [0.0, 0.0, 0.0];
        }

        let los_unit = scale(los, 1.0 / range);
        let rel_vel = [
            target_vel[0] - missile_vel[0],
            target_vel[1] - missile_vel[1],
            target_vel[2] - missile_vel[2],
        ];
        let closing_velocity = dot(rel_vel, los_unit);
        let los_rate = scale(
            subtract(rel_vel, scale(los_unit, closing_velocity)),
            1.0 / range,
        );

        [
            self.nav_gain * closing_velocity.abs() * los_rate[0],
            self.nav_gain * closing_velocity.abs() * los_rate[1],
            self.nav_gain * closing_velocity.abs() * los_rate[2],
        ]
    }
}

pub fn dot(lhs: [f64; 3], rhs: [f64; 3]) -> f64 {
    lhs[0] * rhs[0] + lhs[1] * rhs[1] + lhs[2] * rhs[2]
}

pub fn norm(vector: [f64; 3]) -> f64 {
    dot(vector, vector).sqrt()
}

pub fn normalize(vector: [f64; 3]) -> [f64; 3] {
    let magnitude = norm(vector);
    if magnitude < 1e-6 {
        [0.0, 0.0, 0.0]
    } else {
        scale(vector, 1.0 / magnitude)
    }
}

pub fn scale(vector: [f64; 3], scalar: f64) -> [f64; 3] {
    [vector[0] * scalar, vector[1] * scalar, vector[2] * scalar]
}

pub fn add(lhs: [f64; 3], rhs: [f64; 3]) -> [f64; 3] {
    [lhs[0] + rhs[0], lhs[1] + rhs[1], lhs[2] + rhs[2]]
}

pub fn subtract(lhs: [f64; 3], rhs: [f64; 3]) -> [f64; 3] {
    [lhs[0] - rhs[0], lhs[1] - rhs[1], lhs[2] - rhs[2]]
}
