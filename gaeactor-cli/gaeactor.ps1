<#
.SYNOPSIS
  gaeactor — CLI for gaeactor-cli control plane (Windows PowerShell 5.1+)

.DESCRIPTION
  Wraps the gaeactor-cli HTTP API as a CLI following CLI_INTERFACE_SPEC.md.

.EXAMPLE
  gaeactor status
  gaeactor snapshot --recordSig my-scenario
  gaeactor entity +list
  gaeactor entity +action --agentId aac469e --action SET_SPEED --params @{speed=150}
  gaeactor sim +speed --value 2
#>

param(
  [string]$BaseUrl = "",
  [switch]$Json = $false,
  [switch]$Verbose = $false,
  [Parameter(Position = 0)]
  [ValidateSet("status","snapshot","entity","env","sim","events","dispatch","schema","health","capabilities")]
  [string]$Command = "",
  [Parameter(Position = 1)]
  [string]$SubCommand = "",
  [string]$AgentId = "", [string]$Action = "", $Params = $null,
  [string[]]$EntityIds = @(), [string]$RecordSig = "", [string]$PatternId = "",
  [string]$AreaId = "", $Model = $null,
  $Objects = $null, $Options = $null,
  [double]$SpeedValue = 1,
  [int]$Page = 1, [int]$PageSize = 20, $Filters = $null,
  [string]$View = "compact",
  [int]$TickId = 0, [string]$PlanId = "", [string]$Commands = "", [string]$Actions = "",
  [Parameter(ValueFromRemainingArguments = $true)]
  [string[]]$RemainingArgs = @()
)

$ErrorActionPreference = "Stop"

# ── Resolve base URL ───────────────────────────────────────────
if (-not $BaseUrl) { $BaseUrl = $env:GAEACTOR_URL }
if (-not $BaseUrl) { $BaseUrl = "http://127.0.0.1:3013" }
$BaseUrl = $BaseUrl.TrimEnd("/")

# ── PS 5.1 helper (no ?? operator) ─────────────────────────────
function _coalesce { param($a, $b) if ($null -ne $a -and $a -ne "") { $a } else { $b } }

# ── Output helpers ─────────────────────────────────────────────
function Write-Dim  { if (-not $Json) { Write-Host $args -ForegroundColor DarkGray } }
function Write-OK   { if (-not $Json) { Write-Host $args -ForegroundColor Green } }
function Write-Warn { if (-not $Json) { Write-Host $args -ForegroundColor Yellow } }
function Write-Err  { if (-not $Json) { Write-Host $args -ForegroundColor Red } }
function Write-H1   { if (-not $Json) { Write-Host $args -ForegroundColor Cyan } }
function Write-H2   { if (-not $Json) { Write-Host $args -ForegroundColor Magenta } }
function Write-Bold { if (-not $Json) { Write-Host $args -ForegroundColor White } }

# ── Command ID generator ───────────────────────────────────────
function New-CommandId {
  $ts = [Math]::Floor((Get-Date -UFormat %s))
  $rnd = -join ((48..57)+(97..102) | Get-Random -Count 6 | %{ [char]$_ })
  return "cli-${ts}-${rnd}"
}

# ── HTTP call wrapper ──────────────────────────────────────────
function Invoke-GaeactorApi {
  param([string]$Method="GET", [string]$Path="/", $Body=$null)
  $uri = "${BaseUrl}${Path}"
  $bodyJson = ""
  if ($Body) { $bodyJson = if ($Body -is [string]) { $Body } else { $Body | ConvertTo-Json -Depth 10 -Compress } }
  if ($Verbose) { Write-Dim ">>> $Method $uri"; if ($bodyJson) { Write-Dim $bodyJson } }
  $sw = [System.Diagnostics.Stopwatch]::StartNew()
  try {
    $h = @{ "Content-Type"="application/json" }
    $splat = @{ Uri=$uri; Method=$Method; Headers=$h; UseBasicParsing=$true; TimeoutSec=30 }
    if ($bodyJson) { $splat["Body"] = $bodyJson }
    $result = Invoke-RestMethod @splat
    $sw.Stop()
    if ($Verbose) { Write-Dim "<<< $($sw.ElapsedMilliseconds)ms" }
    return $result
  } catch {
    $sw.Stop()
    if ($_.Exception.Response) {
      $sc = [int]$_.Exception.Response.StatusCode
      $rdr = New-Object System.IO.StreamReader($_.Exception.Response.GetResponseStream())
      $rb = $rdr.ReadToEnd()
      Write-Err "HTTP $sc ($($sw.ElapsedMilliseconds)ms)"
      if ($rb) { try { $rb|ConvertFrom-Json|ConvertTo-Json -Depth 6 } catch { Write-Err $rb } }
    } else {
      Write-Err "Connection failed: $($_.Exception.Message)"
      Write-Err "gaeactor-cli not running? Try: cd gaeactor-cli && npm run dev"
    }
    exit 1
  }
}

# ── Command envelope builder ───────────────────────────────────
function New-CommandEnvelope {
  param([string]$CommandName, [hashtable]$Payload=@{})
  return @{
    command_id = New-CommandId
    session_id = "gaeactor-cli-session"
    actor = @{
      actor_id="cli-user"; actor_type="human"; roles=@("admin")
      scopes=@("world.read","world.write","environment.read","environment.write")
      source_adapter="cli"
    }
    name=$CommandName; version="v1"
    timing=@{apply_mode="immediate"}
    execution=@{dry_run=$false; priority="normal"}
    payload=$Payload
  }
}

# ── Pretty-print platform ──────────────────────────────────────
function Write-Platform {
  param($p, [int]$Index)
  $name = _coalesce $p.name (_coalesce $p.label (_coalesce $p.agentId (_coalesce $p.id "—")))
  $id   = _coalesce $p.agentId (_coalesce $p.id "—")
  $team = _coalesce $p.iffcode (_coalesce $p.team "—")
  $role = _coalesce $p.role "—"
  $pos  = $p.position
  $lon  = if ($pos.lon) { [math]::Round($pos.lon,4) } else { "—" }
  $lat  = if ($pos.lat) { [math]::Round($pos.lat,4) } else { "—" }
  $hgt  = if ($pos.hgt) { $pos.hgt } elseif ($pos.alt) { $pos.alt } else { "—" }
  $spd  = if ($null -ne $p.speed) { [math]::Round($p.speed,0) } else { "—" }
  $hdg  = if ($null -ne $p.azimuth) { [math]::Round($p.azimuth,0) } elseif ($null -ne $p.heading) { [math]::Round($p.heading,0) } else { "—" }
  Write-Host "  [$Index] " -NoNewline -ForegroundColor DarkGray
  Write-Host $name -NoNewline -ForegroundColor White
  Write-Host "  $id" -ForegroundColor DarkGray
  $detail = "team=$team  role=$role"
  if ($lon -ne "—" -or $lat -ne "—") { $detail += "  pos=($lon, $lat) h=$hgt" }
  if ($spd -ne "—" -or $hdg -ne "—") { $detail += "  spd=$spd  hdg=${hdg}°" }
  if ($p.instanceName) { $detail += "  instance=$($p.instanceName)" }
  if ($p.agentKey)     { $detail += "  key=$($p.agentKey)" }
  Write-Dim "       $detail"
}

# ── Usage ──────────────────────────────────────────────────────
function Gaeactor-Usage {
  Write-Host ""
  Write-Host "gaeactor — control-plane CLI for gaeactor-cli" -ForegroundColor Cyan
  Write-Host ""
  Write-Host "Usage:  ./gaeactor.ps1 <command> [args...]" -ForegroundColor White
  Write-Host ""
  Write-Host "Debug / Inspection:" -ForegroundColor Gray
  Write-Host "  status                         Health + capabilities"
  Write-Host "  snapshot [--recordSig <sig>]   Full world snapshot"
  Write-Host ""
  Write-Host "Entity:   entity +list | +runtime --ids <id,..> | +action --agentId <id> --action <name>"
  Write-Host "Env:      env +overview | +weather --areaId <id> | +collision --objects <json>"
  Write-Host "Sim:      sim +speed --value <n>"
  Write-Host "Events:   events +page [--page <n>] [--size <n>]"
  Write-Host ""
  Write-Host "Advanced: dispatch | schema | health | capabilities"
  Write-Host "Options:  --baseUrl <url>  --json  --verbose"
  Write-Host ""
}

# ═══════════════════════════════════════════════════════════════
#  Command implementations
# ═══════════════════════════════════════════════════════════════

function Gaeactor-Cmd-status {
  Write-H1 "═══ gaeactor-cli status ═══"
  Write-Dim "Base URL: $BaseUrl"
  Write-Host ""
  $health = Invoke-GaeactorApi -Path "/health"
  if ($Json) { $health|ConvertTo-Json -Depth 4; return }
  Write-OK "Health: $($health.status)  backend=$($health.backend)  v=$($health.version)"
  Write-Dim "  Server time: $($health.timestamp)"
  Write-Host ""
  $caps = Invoke-GaeactorApi -Path "/runtime/capabilities"
  foreach ($group in @("capabilities","runtime","health")) {
    $obj = $caps.$group
    if ($obj) {
      Write-H2 "$group`:"
      $obj.PSObject.Properties | %{
        $m = if($_.Value){"+"}else{"-"}
        $c = if($_.Value){"Green"}else{"DarkGray"}
        Write-Host "  $m  $($_.Name)" -ForegroundColor $c
      }
      Write-Host ""
    }
  }
}

function Gaeactor-Cmd-snapshot {
  $sig = if ($RecordSig) { $RecordSig }
         elseif ($RemainingArgs.Count -gt 0) { $RemainingArgs[0] }
         else { "observe" }
  Write-H1 "═══ Snapshot: $sig ═══"
  Write-Dim "Fetching from $BaseUrl ...`n"
  $snap = Invoke-GaeactorApi -Path "/runtime/snapshot?recordSig=$([uri]::EscapeDataString($sig))&view=$View"
  if ($Json) { $snap|ConvertTo-Json -Depth 8; return }
  Write-Bold "Session: $($snap.recordSig)  |  simTime: $($snap.simTime)"
  if ($snap.health) {
    $h=$snap.health
    Write-Dim "Health:  gaeactor=$($h.gaeactor)  envSocket=$($h.envSocket)  hubHttp=$($h.hubHttp)`n"
  }

  $platforms = _coalesce $snap.platforms @()
  Write-H2 "■ Platforms ($($platforms.Count))"
  if ($platforms.Count -eq 0) { Write-Dim "  (none)" }
  else { for ($i=0; $i -lt $platforms.Count; $i++) { Write-Platform -p $platforms[$i] -Index ($i+1) } }

  $targets = _coalesce $snap.targets @()
  Write-Host ""
  Write-H2 "◉ Targets ($($targets.Count))"
  if ($targets.Count -eq 0) { Write-Dim "  (none)" }
  else {
    foreach ($t in $targets) {
      $tid = _coalesce $t.targetId (_coalesce $t.id "—")
      $tnm = _coalesce $t.targetName (_coalesce $t.label $tid)
      $src = _coalesce $t.sourceAgentId "—"
      Write-Host "  [$src → $tid] " -NoNewline -ForegroundColor DarkGray
      Write-Host $tnm -ForegroundColor White
      Write-Dim "       dist=$($t.distance)  lon=$($t.lon)  lat=$($t.lat)  type=$($t.targetType)"
    }
  }

  $tracks = _coalesce $snap.tracks @()
  Write-Host ""
  Write-H2 "◉ Tracks ($($tracks.Count))"
  if ($tracks.Count -eq 0) { Write-Dim "  (none)" }
  else { foreach ($tr in $tracks) { Write-Dim "  [$($tr.sourceAgentId) → $($tr.targetId)]  score=$($tr.sourceScore)  dist=$($tr.distance)" } }

  $events = _coalesce $snap.recentEvents @()
  Write-Host ""
  Write-H2 "⚡ Recent Events ($($events.Count))"
  if ($events.Count -eq 0) { Write-Dim "  (none)" }
  else { foreach ($evt in $events) { Write-Dim "  [$(_coalesce $evt.type '—')]  $(_coalesce $evt.timeEventName (_coalesce $evt.eventId ''))" } }

  $formations = _coalesce $snap.formations @()
  if ($formations.Count -gt 0) {
    Write-Host ""
    Write-H2 "■ Formations ($($formations.Count))"
    foreach ($fm in $formations) {
      $fn = _coalesce $fm.formationName (_coalesce $fm.formation_name (_coalesce $fm.formationSig "—"))
      $mb = _coalesce $fm.formationMembers (_coalesce $fm.formation_members @())
      Write-Dim "  $fn ($($mb.Count) members)"
    }
  }
  Write-Host ""
}

function Gaeactor-Cmd-entity {
  switch ($SubCommand) {
    "+list" {
      Write-H1 "═══ entity +list ═══"
      $env = New-CommandEnvelope -CommandName "world.entity.query.loaded"
      $r = Invoke-GaeactorApi -Method POST -Path "/commands" -Body $env
      if ($Json) { $r|ConvertTo-Json -Depth 6; return }
      if ($r.status -eq "applied" -and $r.data) {
        $agents  = _coalesce $r.data.agentsId (_coalesce $r.data.agents_id @())
        $pats    = _coalesce $r.data.patternAgents (_coalesce $r.data.pattern_agents @())
        Write-OK "Loaded: $($agents.Count) agents, $($pats.Count) pattern entries`n"
        foreach ($pa in $pats) {
          $ai  = _coalesce $pa.agentId "—"
          $lab = _coalesce $pa.agentLabel (_coalesce $pa.agentKey "—")
          $iff = _coalesce $pa.iffcode "—"
          Write-Host "  $ai" -NoNewline -ForegroundColor DarkGray
          Write-Host "  $lab" -NoNewline -ForegroundColor White
          Write-Dim "  iff=$iff  key=$($pa.agentKey)  inst=$($pa.instanceName)"
        }
      } else { Write-Warn "Status: $($r.status)"; if ($r.errors) { $r.errors|ConvertTo-Json -Depth 4 } }
    }
    "+runtime" {
      $ids = if ($EntityIds.Count -gt 0) { $EntityIds } else { $RemainingArgs }
      if ($ids.Count -eq 0) { Write-Err "Usage: gaeactor entity +runtime --ids id1,id2,..."; exit 1 }
      Write-H1 "═══ entity +runtime: $($ids -join ', ') ═══"
      $env = New-CommandEnvelope -CommandName "world.entity.query.runtime" -Payload @{entity_ids=@($ids)}
      $r = Invoke-GaeactorApi -Method POST -Path "/commands" -Body $env
      if ($Json) { $r|ConvertTo-Json -Depth 6; return }
      Write-OK "Status: $($r.status)  by=$($r.handledBy)"
      if ($r.data) { $r.data|ConvertTo-Json -Depth 6 }
    }
    "+action" {
      if (-not $AgentId -or -not $Action) {
        Write-Err @"
Usage: gaeactor entity +action --agentId <id> --action <name> [--params @{...}]
Actions: POINT_FLY SET_ROUTE SET_SPEED SET_TARGET SET_HANDLE_AGENTS FIRE DETONATE PAUSE RESUME STOP
Example: gaeactor entity +action --agentId aac469e --action SET_SPEED --params @{speed=150}
"@; exit 1
      }
      $pl = @{ agent_id=$AgentId; action=$Action }
      $pl["params"] = if ($Params) { if ($Params -is [hashtable]) { $Params } elseif ($Params -is [string]) { $Params|ConvertFrom-Json } else { @{} } } else { @{} }
      if ($RecordSig) { $pl["recordSig"]=$RecordSig }
      if ($PatternId)  { $pl["patternId"]=$PatternId }
      Write-H1 "═══ entity +action: $AgentId → $Action ═══"
      $env = New-CommandEnvelope -CommandName "world.entity.command.action" -Payload $pl
      $r = Invoke-GaeactorApi -Method POST -Path "/commands" -Body $env
      if ($Json) { $r|ConvertTo-Json -Depth 6; return }
      Write-OK "Status: $($r.status)  by=$($r.handledBy)"
      if ($r.trace) { Write-Dim "  adapter=$($r.trace.adapter)  method=$($r.trace.legacy_method)" }
      if ($r.errors -and $r.errors.Count -gt 0) { Write-Err "Errors:"; $r.errors|ConvertTo-Json -Depth 4 }
    }
    default { Write-Err "Unknown entity command: $SubCommand`n  Available: +list, +runtime, +action"; exit 1 }
  }
}

function Gaeactor-Cmd-env {
  switch ($SubCommand) {
    "+overview" {
      Write-H1 "═══ env +overview ═══"
      $r = Invoke-GaeactorApi -Method POST -Path "/commands" -Body (New-CommandEnvelope -CommandName "environment.query.overview")
      if ($Json) { $r|ConvertTo-Json -Depth 6; return }
      Write-OK "Status: $($r.status)  by=$($r.handledBy)"
      if ($r.data) { $r.data|ConvertTo-Json -Depth 6 }
    }
    "+weather" {
      if (-not $AreaId) { Write-Err "Usage: gaeactor env +weather --areaId <id> --model @{...}"; exit 1 }
      $m = if ($Model) { if ($Model -is [hashtable]) { $Model } else { $Model|ConvertFrom-Json } } else { @{} }
      Write-H1 "═══ env +weather: $AreaId ═══"
      $r = Invoke-GaeactorApi -Method POST -Path "/commands" -Body (New-CommandEnvelope -CommandName "environment.patch.apply.weather" -Payload @{area_id=$AreaId; model=$m})
      if ($Json) { $r|ConvertTo-Json -Depth 6; return }
      Write-OK "Status: $($r.status)"
    }
    "+collision" {
      $ov = if ($Objects) { if ($Objects -is [string]) { $Objects|ConvertFrom-Json } else { $Objects } } else { @() }
      $ov2= if ($Options)  { if ($Options -is [string])  { $Options|ConvertFrom-Json }  else { $Options }  } else { @{} }
      Write-H1 "═══ env +collision ═══"
      $r = Invoke-GaeactorApi -Method POST -Path "/commands" -Body (New-CommandEnvelope -CommandName "environment.query.collision" -Payload @{objects=$ov; options=$ov2})
      if ($Json) { $r|ConvertTo-Json -Depth 6; return }
      Write-OK "Status: $($r.status)"
      if ($r.data) { $r.data|ConvertTo-Json -Depth 6 }
    }
    default { Write-Err "Unknown env command: $SubCommand`n  Available: +overview, +weather, +collision"; exit 1 }
  }
}

function Gaeactor-Cmd-sim {
  if ($SubCommand -ne "+speed") { Write-Err "Unknown sim command: $SubCommand`n  Available: +speed"; exit 1 }
  Write-H1 "═══ sim +speed: $SpeedValue ═══"
  $r = Invoke-GaeactorApi -Method POST -Path "/commands" -Body (New-CommandEnvelope -CommandName "simulation.runtime.speed.set" -Payload @{speed=$SpeedValue})
  if ($Json) { $r|ConvertTo-Json -Depth 6; return }
  Write-OK "Speed → $SpeedValue  status: $($r.status)"
}

function Gaeactor-Cmd-events {
  if ($SubCommand -ne "+page") { Write-Err "Unknown events command: $SubCommand`n  Available: +page"; exit 1 }
  $f = if ($Filters) { if ($Filters -is [hashtable]) { $Filters } else { $Filters|ConvertFrom-Json } } else { @{} }
  Write-H1 "═══ events +page: page=$Page size=$PageSize ═══"
  $r = Invoke-GaeactorApi -Method POST -Path "/commands" -Body (New-CommandEnvelope -CommandName "events.query.page" -Payload @{page=$Page; page_size=$PageSize; filters=$f})
  if ($Json) { $r|ConvertTo-Json -Depth 8; return }
  Write-OK "Status: $($r.status)  by=$($r.handledBy)"
  if ($r.data) {
    $evts = _coalesce $r.data.timelines (_coalesce $r.data.events @())
    Write-Host "  Count: $($evts.Count)" -ForegroundColor Gray
    foreach ($evt in $evts) { Write-Dim "  [$($evt.timeEventStart)] $(_coalesce $evt.timeEventName $evt.type)" }
  }
}

function Gaeactor-Cmd-dispatch {
  if (-not $RecordSig) { Write-Err "Usage: gaeactor dispatch --recordSig <sig> --tickId <n> [--actions <json>]"; exit 1 }
  $cmds = if ($Commands) { $Commands|ConvertFrom-Json } else { @() }
  $acts = if ($Actions)  { $Actions|ConvertFrom-Json }  else { @() }
  Write-H1 "═══ dispatch: $RecordSig tick=$TickId ═══"
  $body = @{ recordSig=$RecordSig; tickId=$TickId; commands=$cmds; actions=$acts }
  if ($PlanId) { $body["planId"]=$PlanId }
  $r = Invoke-GaeactorApi -Method POST -Path "/runtime/dispatch/batch" -Body $body
  if ($Json) { $r|ConvertTo-Json -Depth 6; return }
  Write-OK "Tick=$($r.tickId)  results=$($r.results.Count)"
  foreach ($res in $r.results) {
    $m = if($res.status -eq "APPLIED" -or $res.status -eq "ACCEPTED"){"+"}else{"!"}
    $c = if($res.status -eq "APPLIED" -or $res.status -eq "ACCEPTED"){"Green"}else{"Red"}
    Write-Host "  $m $($res.commandId): $($res.status)" -ForegroundColor $c
    if ($res.errors -and $res.errors.Count -gt 0) { $res.errors|ConvertTo-Json -Depth 4 }
  }
}

function Gaeactor-Cmd-schema {
  $name = if ($RemainingArgs.Count -gt 0) { $RemainingArgs[0] } else { "" }
  if (-not $name) { Write-Err "Usage: gaeactor schema <command-name>"; exit 1 }
  Write-H1 "═══ Schema: $name ═══"
  Invoke-GaeactorApi -Path "/runtime/schema/commands/$([uri]::EscapeDataString($name))" | ConvertTo-Json -Depth 8
}

function Gaeactor-Cmd-health {
  $r = Invoke-GaeactorApi -Path "/health"
  if ($Json) { $r|ConvertTo-Json -Depth 4; return }
  Write-OK "Health: $($r.status)  backend=$($r.backend)  v=$($r.version)"
}

function Gaeactor-Cmd-capabilities {
  Invoke-GaeactorApi -Path "/capabilities" | ConvertTo-Json -Depth 6
}

# ═══════════════════════════════════════════════════════════════
switch ($Command) {
  ""           { Gaeactor-Usage }
  "status"     { Gaeactor-Cmd-status }
  "snapshot"   { Gaeactor-Cmd-snapshot }
  "entity"     { Gaeactor-Cmd-entity }
  "env"        { Gaeactor-Cmd-env }
  "sim"        { Gaeactor-Cmd-sim }
  "events"     { Gaeactor-Cmd-events }
  "dispatch"   { Gaeactor-Cmd-dispatch }
  "schema"     { Gaeactor-Cmd-schema }
  "health"     { Gaeactor-Cmd-health }
  "capabilities" { Gaeactor-Cmd-capabilities }
  default      { Gaeactor-Usage }
}
