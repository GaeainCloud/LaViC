# PX4 CTBR Fixed-Wing Test Scenario

This agent is a fixed-wing-only LaViC test scenario for `iagnt_dynamics_px4_ctbr`.

The scenario enables internal waypoint guidance in `iagnt_dynamics_px4_ctbr` and
seeds a six-point fixed-wing route. Runtime waypoint packs may be spline-refined
by the agent data driver, so the dynamics plugin filters fixed-wing guidance
targets with `waypoint_guidance.fixed_wing_min_waypoint_spacing_m` before
tracking them. Fixed-wing waypoint guidance also enables coordinated-turn yaw
rate generation so a bank command changes heading in the CTBR model. At high
simulation speed, `waypoint_guidance.control_substep_dt_max_s` keeps guidance
and control inputs refreshed on smaller time steps instead of holding one input
for an entire accelerated runtime frame.
Terminal orbiting uses the final waypoint as the orbit center and
`waypoint_guidance.orbit_radius_m` as the commanded radius; the fixed-wing
guidance adds feed-forward bank for that radius plus radial-error correction so
the orbit does not wash out into an ever-growing circle.
For high-speed multi-instance runs, `high_speed_physics_substep_count_max` caps
the amount of 6DOF physics work each instance can do during one accelerated
runtime frame, and `waypoint_guidance.high_speed_control_substep_count_max`
caps guidance refresh work while normal-speed fidelity remains higher. The
runtime keeps a conservative 100 ms base step by default and relies on bounded
runtime publish intervals plus explicit `stepintervalctrl` changes when higher
data cadence is needed. High-speed outer ticks are limited to 45 Hz by default,
configurable with `LAVIC_MAX_OUTER_STEP_HZ`. Runtime data publish intervals default to 33 ms and
can be tuned with `LAVIC_RUNTIME_OUTPUT_SYNC_INTERVAL_MS`,
`LAVIC_RUNTIME_ECAL_PUBLISH_INTERVAL_MS`, and
`LAVIC_RUNTIME_COMMSTACK_PUBLISH_INTERVAL_MS`.

The seeded fixed-wing envelope is intentionally maneuver-tolerant for route and
guidance debugging: it raises the configured angle-of-attack, sideslip, bank,
and load-factor thresholds under `fixed_wing_aero` and `fixed_wing_envelope`.
This keeps normal waypoint turns and later complex maneuvers from immediately
falling into the dynamic stall/spin loss-of-control path.

The scenario also exposes manual override actions:

- `60` / `ManualPx4Ctbr`: direct `DoubleVector [thrust, roll_rate, pitch_rate, yaw_rate]`.
- `999` / `Idle`: clears the active CTBR input.

It does not seed takeoff, land, hover, or level-flight helper actions. Manual
fixed-wing behavior can still be tested through direct CTBR:

```text
dyn_set_mode(Agent, "PX4CTBR", 60, Numbers([thrust, roll_rate, pitch_rate, yaw_rate]), true);
```

The dedicated seed script is:

```bash
cd LaViCDeploy
./scripts/dev/seed-px4-ctbr-fixed-wing-scenario.sh
```

It creates these local test records:

- Simulation: `sostep_px4_ctbr_fixed_wing_manual`
- Running pattern: `pttn_px4_ctbr_fixed_wing_manual`
- Agent instance: `240000000000000102`
- DOE config: `doecfg_px4_ctbr_fixed_wing_manual`

The seeded dynamics config uses `vehicle_type: fixed_wing`. Thrust acts along
body +X; lift is generated from forward speed and angle of attack. Zero-thrust
glide is allowed here by setting `zero_thrust_glide_enabled: true` and
`zero_thrust_glide_disabled: false`. The rendered heading is the same yaw used
by the dynamics; this scenario seeds the actual initial azimuth as `60` degrees
to align with the first route leg. A manual level `[0.7, 0, 0, 0]` command
accelerates along that heading, and a positive pitch-rate command such as
`[0.7, 0, 0.12, 0]` pitches up and should produce lift.

Horizontal wind is read from environment-service `getWeather` when `wind_enabled` is true. `windDirection`/`wind_dir` and frontend `weatherModelVars` (`value` as speed, `range` as direction) use the map wind-field convention: `0` blows north and `90` blows east. The fixed-wing aerodynamic model uses ground velocity minus horizontal wind as airspeed, and the ground track receives horizontal wind drift for any valid wind speed through `wind_drift_gain`; `wind_resistance_mps` remains the non-fixed-wing wind loss threshold. Fixed-wing strong-wind and sideslip behavior now flows through the model-level air data and envelope state (`airspeed`, `alpha`, `beta`, `qbar`, `envelope_state`, `control_authority`) instead of a separate plugin-level wind-stall glide path.
