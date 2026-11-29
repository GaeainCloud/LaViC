<#
.SYNOPSIS
  Stop runtime-agent process by port or PID.

.DESCRIPTION
  Finds and kills the runtime-agent process. Works even if the
  process was started without the daemon script (no PID file).

.PARAMETER Port
  TCP port to search for (default: 8096). The script finds the
  process listening on this port and kills it.

.PARAMETER Pid
  Specific process ID to kill. Overrides port-based detection.

.PARAMETER Force
  Skip graceful shutdown, send force kill immediately.

.PARAMETER Restart
  After stopping, wait until port is free.

.EXAMPLE
  # Stop runtime-agent on default port 8096
  .\scripts\stop.ps1

.EXAMPLE
  # Stop on a custom port
  .\scripts\stop.ps1 -Port 8097

.EXAMPLE
  # Kill a specific PID
  .\scripts\stop.ps1 -Pid 12345 -Force
#>

param(
  [int]$Port = 8096,
  [int]$Pid = 0,
  [switch]$Force = $false,
  [switch]$Restart = $false
)

$ErrorActionPreference = "Stop"

# ── Colours ──────────────────────────────────────────────────
function Write-OK   { Write-Host "  [OK]" -ForegroundColor Green; }
function Write-WarnMsg { Write-Host "  [WARN] $args" -ForegroundColor Yellow; }
function Write-Err  { Write-Host "  [ERR] $args" -ForegroundColor Red; }
function Write-Info { Write-Host "  [INFO] $args" -ForegroundColor Gray; }

# ── Find process by port ─────────────────────────────────────
function Find-ProcessByPort {
  param([int]$SearchPort)
  try {
    $conn = Get-NetTCPConnection -LocalPort $SearchPort -State Listen -ErrorAction SilentlyContinue |
      Select-Object -First 1
    if ($conn) { return $conn.OwningProcess }
  } catch { }
  return 0
}

# ── Kill process tree ────────────────────────────────────────
function Stop-ProcessTree {
  param([int]$ProcessId)

  # Graceful: close main window first
  if (-not $Force) {
    try {
      $proc = Get-Process -Id $ProcessId -ErrorAction SilentlyContinue
      if ($proc) {
        Write-Info "Sending graceful shutdown to PID $ProcessId ..."
        $proc.CloseMainWindow() | Out-Null
        Start-Sleep -Seconds 2
      }
    } catch { }
  }

  # Check if still alive
  $proc = Get-Process -Id $ProcessId -ErrorAction SilentlyContinue
  if (-not $proc) { return $true }

  Write-WarnMsg "Force killing PID $ProcessId ..."
  Stop-Process -Id $ProcessId -Force -ErrorAction SilentlyContinue
  Start-Sleep -Milliseconds 500

  $proc = Get-Process -Id $ProcessId -ErrorAction SilentlyContinue
  return (-not $proc)
}

# ═════════════════════════════════════════════════════════════
#  Main
# ═════════════════════════════════════════════════════════════

Write-Host ""
Write-Host "=== Runtime-Agent Stop ===" -ForegroundColor Cyan
Write-Host ""

# Determine target PID
$targetPid = $Pid
if ($targetPid -eq 0) {
  $targetPid = Find-ProcessByPort -SearchPort $Port
}

if ($targetPid -eq 0) {
  Write-Info "No runtime-agent process found on port $Port."
  Write-Host ""
  exit 0
}

# Show process info
try {
  $proc = Get-Process -Id $targetPid -ErrorAction SilentlyContinue
  if ($proc) {
    Write-Info "Found process: $($proc.ProcessName) (PID $targetPid, port $Port)"
    Write-Info "Memory: $([math]::Round($proc.WorkingSet64 / 1MB, 1)) MB"
  }
} catch { }

Write-Host ""

# Kill the process
$killed = Stop-ProcessTree -ProcessId $targetPid

# Verify port is free
$maxWait = 10
$waited = 0
while ($waited -lt $maxWait) {
  $stillOnPort = Find-ProcessByPort -SearchPort $Port
  if ($stillOnPort -eq 0) { break }
  Write-Info "Waiting for port $Port to free... ($waited s)"
  Start-Sleep -Seconds 1
  $waited++
}

$stillOnPort = Find-ProcessByPort -SearchPort $Port
if ($stillOnPort -ne 0) {
  Write-Err "Port $Port is still occupied after ${waited}s."
  Write-Err "Manual cleanup: taskkill /F /PID $stillOnPort"
  Write-Host ""
  exit 1
}

Write-OK "runtime-agent stopped. Port $Port is free."
Write-Host ""

if ($Restart) {
  Write-Info "Port freed. You can now start a new instance."
}

exit 0
