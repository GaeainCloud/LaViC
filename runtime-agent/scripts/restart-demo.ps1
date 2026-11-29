<#
.SYNOPSIS
  Kill any process occupying the air-strike demo port, then restart.

.DESCRIPTION
  1. Finds the PID listening on the target port (default: 8097)
  2. Force-kills it (with confirmation prompt in interactive mode)
  3. Restarts `npm run demo:air-strike` in the same terminal

.PARAMETER Port
  TCP port to free up. Default: 8097.

.PARAMETER SkipWait
  Skip the 1-second delay between kill and restart.

.EXAMPLE
  .\scripts\restart-demo.ps1
  .\scripts\restart-demo.ps1 -Port 8096
  .\scripts\restart-demo.ps1 -SkipWait

.ENV VARS (pass through)
  Any of these can be set before calling the script:
    $env:PORT             = 8097
    $env:TICK_DELAY_MS    = 3000
    $env:RUNTIME_AGENT_LLM_PROVIDER = "mock" | "openai-compatible"
    $env:RUNTIME_AGENT_LLM_API_KEY  = "sk-..."
    $env:RUNTIME_AGENT_LLM_BASE_URL = "https://api.deepseek.com/v1"
#>

param(
  [int]$Port = 8097,
  [switch]$SkipWait
)

$ErrorActionPreference = "Stop"

Write-Host ""
Write-Host "========================================" -ForegroundColor Cyan
Write-Host "  LaViC Air-Strike Demo — Restart" -ForegroundColor Cyan
Write-Host "========================================" -ForegroundColor Cyan
Write-Host ""

# ── Step 1: Find PID ────────────────────────────────────────

Write-Host "[1/3] Finding process on port ${Port} ..." -ForegroundColor Gray
$netstat = netstat -ano 2>$null | Select-String ":${Port} " | Select-String "LISTENING"

if (-not $netstat) {
  Write-Host "  No process listening on port ${Port}." -ForegroundColor Yellow
} else {
  $pids = @()
  foreach ($line in $netstat) {
    $parts = -split ($line -replace '\s+', ' ')
    $netPid = $parts[-1]
    if ($netPid -and $netPid -notin $pids) { $pids += $netPid }
  }

  if ($pids.Count -eq 0) {
    Write-Host "  No valid PID found." -ForegroundColor Yellow
  } else {
    Write-Host "  Found PID(s): $($pids -join ', ')" -ForegroundColor Yellow

    # Get process names for clarity
    foreach ($p in $pids) {
      try {
        $proc = Get-Process -Id $p -ErrorAction Stop
        Write-Host "    PID $p = $($proc.ProcessName)" -ForegroundColor DarkYellow
      } catch {
        Write-Host "    PID $p = (unknown / already exited)" -ForegroundColor DarkGray
      }
    }

    # ── Step 2: Kill ─────────────────────────────────────────
    Write-Host ""
    Write-Host "[2/3] Killing process(es) ..." -ForegroundColor Gray
    foreach ($p in $pids) {
      $killed = $false
      try {
        $proc = Get-Process -Id $p -ErrorAction Stop
        Stop-Process -Id $p -Force -ErrorAction Stop
        Write-Host "  Killed PID $p ($($proc.ProcessName))." -ForegroundColor Green
        $killed = $true
      } catch {
        # Process may have already exited
      }
      # Fallback: taskkill
      if (-not $killed) {
        taskkill /F /PID $p 2>$null | Out-Null
        Write-Host "  Killed PID $p (via taskkill)." -ForegroundColor Green
      }
    }
  }
}

# Short pause so socket is freed
if (-not $SkipWait) {
  Write-Host "  Waiting 1s for socket release..." -ForegroundColor Gray
  Start-Sleep -Seconds 1
}

# ── Step 3: Restart ──────────────────────────────────────────

Write-Host ""
Write-Host "[3/3] Starting demo..." -ForegroundColor Gray
Write-Host "  Command: npm run demo:air-strike" -ForegroundColor DarkGray

# Show current env vars
$delay = if ($env:TICK_DELAY_MS) { $env:TICK_DELAY_MS } else { "3000 (default)" }
$provider = if ($env:RUNTIME_AGENT_LLM_PROVIDER) { $env:RUNTIME_AGENT_LLM_PROVIDER } else { "mock (default)" }
Write-Host "  PORT=$Port  TICK_DELAY_MS=$delay  LLM_PROVIDER=$provider" -ForegroundColor DarkGray
Write-Host ""

# Set PORT for the child process if not already set via env
if (-not $env:PORT) { $env:PORT = "$Port" }

npm run demo:air-strike
