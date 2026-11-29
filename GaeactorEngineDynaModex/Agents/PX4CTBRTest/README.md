# PX4 CTBR Test Scenario

This is a standalone test agent configuration for `iagnt_dynamics_px4_ctbr`.

## Available Modes

- `0` / `Takeoff`: uses `takeoff_*` fields in `dynSettings`.
- `1` / `Land`: uses `landing_*` fields in `dynSettings`.
- `2` / `HoverHold`: uses `hover_*`, `altitude_hold_gain`, and `vertical_speed_damping`.
- `20` / `LevelFlight`: uses `level_flight_*` fields in `dynSettings`.
- `30` / `AttitudeHold`: uses `attitude_hold_*` fields in `dynSettings`.
- `60` / `ManualPx4Ctbr`: direct `DoubleVector [thrust, roll_rate, pitch_rate, yaw_rate]`.
- `999` / `Idle`: clears the current CTBR input and holds the current pose.

`thrust` is normalized positive throttle `[0, 1]`. The angular-rate channels are PX4-style FRD body rates in `rad/s`.
Mode `60` also accepts partial vectors: `[thrust]`, `[thrust, roll_rate]`, and `[thrust, roll_rate, pitch_rate]`; omitted vector channels are treated as `0`.
Fixed-wing zero-thrust glide requires both `zero_thrust_glide_enabled: true` and `zero_thrust_glide_disabled: false`; the base multicopter scenario keeps the guard enabled.

Fixed-wing tests can use the dedicated `PX4CTBRFixedWingTest` scenario seeded by `LaViCDeploy/scripts/dev/seed-px4-ctbr-fixed-wing-scenario.sh`. It exposes only manual CTBR and idle actions, with `dynSettings.vehicle_type` set to `fixed_wing`. Thrust accelerates along body +X. Lift is generated from forward airspeed and angle of attack, so level attitude with only thrust rolls along the ground; pitch the nose up to build positive angle of attack before liftoff. The rendered heading is the same yaw used by the dynamics; the fixed-wing test scenario sets the actual initial azimuth to `180` when it should start facing 180 degrees.

Multi-instance load tests can use `LaViCDeploy/scripts/dev/seed-px4-ctbr-load-scenario.sh`. It seeds `PX4 CTBR Load Test 64` (`sostep_px4_ctbr_load_64`) with 64 PX4 CTBR multicopter instances on an 8x8 grid at 80 m altitude. The script refreshes the base `PX4CTBRTest` agent template by default; set `SEED_BASE_PX4_CTBR=0` to skip that. Runtime overrides are supported, for example:

```bash
INSTANCE_COUNT=96 GRID_COLUMNS=12 GRID_SPACING_M=50 START_ALT_M=100 \
  ./LaViCDeploy/scripts/dev/seed-px4-ctbr-load-scenario.sh
```

Ground-contact crash is controlled by `crash_on_ground_contact`. When enabled, the dynamics queries elevation through the environment service; if elevation is unavailable, it uses `ground_contact_default_elevation_m` (`0` by default). Height at `ground + ground_contact_margin_m` is allowed for idle, takeoff, landing, and stable manual control; contact only crashes when the down speed exceeds `ground_contact_crash_down_speed_mps`, horizontal speed exceeds `ground_contact_crash_horizontal_speed_mps`, or roll/pitch exceeds `ground_contact_safe_tilt_deg`. The seeded scenario starts at relative ground height `0` and runs for 120 seconds, so `ManualPx4Ctbr` with thrust above hover can be used as a ground takeoff check.

Horizontal wind is controlled by `wind_enabled`. When enabled, the dynamics queries `getWeather` from the environment service and uses `windSpeed`/`windDirection`, `wind_speed`/`wind_dir`, or frontend `weatherModelVars` (`value` as speed, `range` as direction) for air-relative drag and horizontal ground-track drift. Direction follows the map wind-field convention: `0` blows north, `90` blows east. Any valid wind speed affects the ground track through `wind_drift_gain`; `wind_resistance_mps` is only the loss-of-control threshold. If wind speed exceeds `wind_resistance_mps`, the entity emits `wind_loss_of_control`, stops motion, and exits stepping.

## Action Configuration

Normal flight actions only select a mode. Their default target altitude, thrust, attitude, and control gains come from the LaViC scenario dynamics config:

```text
dyn_set_mode(Agent, "PX4CTBR", 0, true);
dyn_set_mode(Agent, "PX4CTBR", 1, true);
dyn_set_mode(Agent, "PX4CTBR", 2, true);
dyn_set_mode(Agent, "PX4CTBR", 20, true);
dyn_set_mode(Agent, "PX4CTBR", 30, true);
```

Examples in this directory:

- `0-Takeoff.json`: start climb using `dynSettings.takeoff_*`.
- `1-Land.json`: descend using `dynSettings.landing_*`.
- `2-HoverHold.json`: hold configured hover altitude.
- `20-LevelFlight.json`: hold configured level-flight attitude and altitude.
- `30-AttitudeHold.json`: hold configured attitude and thrust.
- `60-HoverHold.json`: direct low-level CTBR example.
- `60-YawRight.json`: direct low-level CTBR example using `paramsObject`.
- `60-PitchForward.json`: direct low-level CTBR example.
- `999-Idle.json`: clears the command.

The main agent file `PX4CTBRTest.json` exposes the same commands as UI actions.
