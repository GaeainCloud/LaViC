# LaViC Params Tacview Add-on

This add-on displays LaViC telemetry, sensing-domain data, and custom parameters
in a right-side Tacview overlay panel. It reads the selected object's
`LaViCPanelData` text property emitted by `lavic-tacview-bridge`.

## Install

1. Copy this `LaViCParams` folder to:

   ```text
   C:\ProgramData\Tacview\AddOns\LaViCParams
   ```

2. Restart Tacview.
3. Open the Tacview menu `LaViC Params`.
4. Keep `Display parameter panel` checked.
5. Select an object in Tacview. The first data line is `agentId`; the following
   lines show instance name, longitude, latitude, altitude, attitude, speed,
   sensing-domain fields, and custom parameters.

## Sensing-domain visibility

New real-time telemetry connections start with every sensing domain hidden.
Right-click anywhere in Tacview's 3D view, then open:

```text
LaViC Sensing Domains > entity > sensing domain
```

Check a sensing domain to show it on the map, or clear it to hide it. The list
contains all sensing domains in the current scenario and is grouped by owning
entity. It is rebuilt only when the context menu is opened; it does not add a
polling loop or an HTTP request.

## Data Flow

The bridge receives LaViC position, sensing-domain, and custom-parameter
websocket frames, then writes each object's panel data to ACMI like this:

```text
LaViCPanelData=agentId=agentA&Instance=J16&Longitude=E%20113.1234567
```

Names and values are URI-encoded by the bridge and decoded by the add-on. The
add-on also falls back to `LaViCCustomParams` for older bridge output.

## Notes

- Longitude and latitude are shown with `E/W` and `N/S`, with seven decimal
  places.
- Tacview shows parameters for the currently selected object.
- If the selected object has no panel sample yet, the panel shows
  `No panel data`.
