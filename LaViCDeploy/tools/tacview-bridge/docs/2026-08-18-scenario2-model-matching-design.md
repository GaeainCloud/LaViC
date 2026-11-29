# Scenario 2 Tacview Entity Matching Design

## Goal

Add Tacview type and shape matching for the scenario named
`场景二-无人机能力验证-电子侦察与压制` without changing the behavior of
previously supported scenarios.

## Matching Strategy

Match stable equipment terms in `instanceName`. Do not depend on runtime agent
IDs or `agentKeyword`, because those values may change when the scenario is
edited or re-imported.

The matcher ignores camp prefixes, numeric sequence suffixes, and copy suffixes.
It recognizes the following equipment families:

- J-16
- electronic-warfare and strike UAVs
- FT-7B and LT-2 bombs
- YJ-91 missile
- MIM-104D missile
- TC-1 missile
- M901 launcher
- AN/MPQ-65 radar
- AN/MSQ-104 ECS
- EPP power trailer
- Humvee
- M167 anti-aircraft gun
- Mirage 2000
- control tower

Existing generic matching remains the fallback. New patterns must be specific
enough that unrelated names from older scenarios do not match accidentally.

## Display Name

Tacview `Name`, `ShortName`, floating-label instance text, and the parameter
panel must use the incoming `instanceName`. The name of the nearest Tacview
built-in shape is never exposed as the entity display name.

Name cleanup may remove transport-only copy suffixes, but must preserve camp,
equipment name, and instance sequence information.

## Type And Shape

Each matched equipment family supplies a Tacview object type and the nearest
available built-in shape. Shape selection is presentation-only and must not
affect entity identity, telemetry, attachment state, or display text.

The implementation must not modify attitude conversion, altitude conversion,
motion interpolation, camp/color resolution, sensing domains, intelligence
targets, or child attachment behavior.

## Integration

Keep scenario-name matching in a small bridge-local helper. Metadata parsing
asks this helper for a profile using `instanceName`; when a profile is found,
its type and shape augment the existing metadata. The original metadata and
generic aliases remain the fallback for all unmatched entities.

## Verification

Add focused tests covering all scenario equipment families and representative
instance-name variants. Retain regression cases for existing J-16, PX4, ground
vehicle, building, bomb, and missile mappings. Run the bridge syntax check and
complete Node test suite.
