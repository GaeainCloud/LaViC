<#
.SYNOPSIS
  Start both gaeactor-cli (LaViC control plane) and runtime-agent (agent decision engine).

.DESCRIPTION
  1. Starts gaeactor-cli in background on port 3013
  2. Waits for gaeactor-cli health check (polls GET /runtime/capabilities)
  3. Starts runtime-agent air-strike demo in foreground
  4. On Ctrl+C, shuts down gaeactor-cli automatically

.PARAMETER GaeactorDir
  Path to the gaeactor-cli project root. Default: ../gaeactor-cli (relative to this script)

.PARAMETER GaeactorPort
  Port for gaeactor-cli. Default: 3013

.PARAMETER AgentPort
  Port for runtime-agent HTTP server. Default: 8097

.PARAMETER LlmBaseUrl
  OpenAI-compatible API base URL. Default: https://api.deepseek.com/v1

.PARAMETER PlannerModel
  LLM model for planner agent. Default: deepseek-chat

.PARAMETER ReviewerModel
  LLM model for reviewer agent. Default: deepseek-chat

.PARAMETER ApiKey
  API key for LLM provider. Reads from env:DEEPSEEK_API_KEY / env:OPENAI_API_KEY if not set.

.PARAMETER SkipHealthCheck
  Skip the gaeactor-cli health check wait loop (not recommended).

.EXAMPLE
  # Minimal: starts gaeactor-cli + runtime-agent with default settings
  .\scripts\start-all.ps1 -ApiKey "sk-xxx"

.EXAMPLE
  # Custom OpenAI provider
  .\scripts\start-all.ps1 -LlmBaseUrl "https://api.openai.com/v1" -PlannerModel "gpt-4o" -ApiKey "sk-xxx"

.EXAMPLE
  # With custom ports
  .\scripts\start-all.ps1 -GaeactorPort 4000 -AgentPort 8080
#>

param(
  [string]$GaeactorDir = "",
  [int]$GaeactorPort = 3013,
  [int]$AgentPort = 8097,
  [string]$LlmBaseUrl = "https://api.deepseek.com/v1",
  [string]$PlannerModel = "deepseek-chat",
  [string]$ReviewerModel = "deepseek-chat",
  [string]$ApiKey = "",
  [switch]$SkipHealthCheck = $false
)

$ErrorActionPreference = "Stop"

throw "CONTROL_PLANE_MODE_DISABLED: the combined V2 launcher is disabled. Configure V1 Hub/Manager and run npm run dev."

# ── Resolve gaeactor-cli path ────────────────────────────────
if (-not $GaeactorDir) {
  $GaeactorDir = Join-Path $PSScriptRoot "..\..\gaeactor-cli"
}
if (-not (Test-Path (Join-Path $GaeactorDir "package.json"))) {
  Write-Host "ERROR: gaeactor-cli not found at $GaeactorDir" -ForegroundColor Red
  Write-Host "  Use -GaeactorDir to specify the correct path." -ForegroundColor Red
  exit 1
}

# ── Resolve API key ─────────────────────────────────────────
if (-not $ApiKey) { $ApiKey = $env:DEEPSEEK_API_KEY }
if (-not $ApiKey) { $ApiKey = $env:OPENAI_API_KEY }
if (-not $ApiKey) {
  Write-Host "ERROR: No API key provided." -ForegroundColor Red
  Write-Host "  Set -ApiKey param, or set env:DEEPSEEK_API_KEY / env:OPENAI_API_KEY" -ForegroundColor Red
  exit 1
}

# ── Banner ───────────────────────────────────────────────────
Write-Host ""
Write-Host "════════════════════════════════════════════════════════" -ForegroundColor Cyan
Write-Host "  LaViC Live — Unified Startup" -ForegroundColor Cyan
Write-Host "════════════════════════════════════════════════════════" -ForegroundColor Cyan
Write-Host ""
Write-Host "  Gaeactor Dir:    $GaeactorDir" -ForegroundColor Gray
Write-Host "  Gaeactor Port:   $GaeactorPort" -ForegroundColor Gray
Write-Host "  Agent Port:      $AgentPort" -ForegroundColor Gray
Write-Host "  LLM Provider:    $LlmBaseUrl" -ForegroundColor Gray
Write-Host "  Planner Model:   $PlannerModel" -ForegroundColor Gray
Write-Host "  Reviewer Model:  $ReviewerModel" -ForegroundColor Gray
Write-Host ""

# ── Step 1: Start gaeactor-cli ─────────────────────────────

$gaeactorUrl = "http://127.0.0.1:$GaeactorPort"

Write-Host "[1/3] Starting gaeactor-cli in background on port $GaeactorPort..." -ForegroundColor Gray

$env:PORT = "$GaeactorPort"

$gaeactorProcess = Start-Process -FilePath "cmd.exe" `
  -ArgumentList "/c", "cd /d `"$GaeactorDir`" && set PORT=$GaeactorPort && npm run dev" `
  -PassThru `
  -NoNewWindow

Write-Host "  gaeactor-cli PID: $($gaeactorProcess.Id)" -ForegroundColor DarkGray

# ── Step 2: Wait for gaeactor-cli health check ─────────────

if (-not $SkipHealthCheck) {
  Write-Host ""
  Write-Host "[2/3] Waiting for gaeactor-cli at $gaeactorUrl ..." -ForegroundColor Gray

  $maxRetries = 60
  $retry = 0
  $ready = $false

  while ($retry -lt $maxRetries -and -not $ready) {
    try {
      $response = Invoke-WebRequest -Uri "$gaeactorUrl/runtime/capabilities" `
        -Method GET -TimeoutSec 2 -UseBasicParsing -ErrorAction Stop
      if ($response.StatusCode -eq 200) {
        $ready = $true
        Write-Host "  gaeactor-cli ready! (took $($retry + 1)s)" -ForegroundColor Green
      }
    } catch {
      $retry++
      if ($retry % 10 -eq 0) {
        Write-Host "  Still waiting... (${retry}s)" -ForegroundColor DarkGray
      }
      Start-Sleep -Milliseconds 1000
    }
  }

  if (-not $ready) {
    Write-Host ""
    Write-Host "  ERROR: gaeactor-cli did not become healthy after ${maxRetries}s" -ForegroundColor Red
    Write-Host "  Check that gaeactor-cli can start correctly:" -ForegroundColor Red
    Write-Host "    cd $GaeactorDir && PORT=$GaeactorPort npm run dev" -ForegroundColor Red
    Stop-Process -Id $gaeactorProcess.Id -Force -ErrorAction SilentlyContinue
    exit 1
  }
} else {
  Write-Host "[2/3] Skipping health check (--SkipHealthCheck)" -ForegroundColor Yellow
  Start-Sleep -Seconds 3
}

# ── Pre-flight: check if runtime-agent port is already occupied ────
try {
  $existingConn = Get-NetTCPConnection -LocalPort $AgentPort -State Listen -ErrorAction SilentlyContinue | Select-Object -First 1
  if ($existingConn) {
    $existingPid = $existingConn.OwningProcess
    Write-Host "WARNING: Port $AgentPort is already in use by PID $existingPid" -ForegroundColor Yellow
    $existingProc = Get-Process -Id $existingPid -ErrorAction SilentlyContinue
    if ($existingProc) {
      Write-Host "  Process: $($existingProc.ProcessName) (PID $existingPid)" -ForegroundColor Yellow
    }
    Write-Host "  Kill it first:" -ForegroundColor Yellow
    Write-Host "    .\scripts\stop.ps1 -Port $AgentPort" -ForegroundColor Yellow
    Write-Host "    or: Stop-Process -Id $existingPid -Force" -ForegroundColor Yellow
    Write-Host ""
    $answer = Read-Host "  Kill it now and continue? [y/N]"
    if ($answer -eq 'y' -or $answer -eq 'Y') {
      Write-Host "  Killing PID $existingPid..." -ForegroundColor Gray
      Stop-Process -Id $existingPid -Force -ErrorAction SilentlyContinue
      Start-Sleep -Milliseconds 500
      $checkAgain = Get-NetTCPConnection -LocalPort $AgentPort -State Listen -ErrorAction SilentlyContinue | Select-Object -First 1
      if ($checkAgain) {
        Write-Host "  ERROR: Process could not be killed. Port $AgentPort still occupied." -ForegroundColor Red
        Stop-Process -Id $gaeactorProcess.Id -Force -ErrorAction SilentlyContinue
        exit 1
      }
      Write-Host "  Port $AgentPort freed." -ForegroundColor Green
    } else {
      Stop-Process -Id $gaeactorProcess.Id -Force -ErrorAction SilentlyContinue
      exit 1
    }
  }
} catch {
  # netstat fallback if Get-NetTCPConnection is unavailable
  try {
    $netstatResult = cmd /c "netstat -ano | findstr `":$AgentPort `" | findstr LISTENING" 2>$null
    if ($netstatResult) {
      Write-Host "WARNING: Port $AgentPort appears to be occupied." -ForegroundColor Yellow
      Write-Host "  Run: .\scripts\stop.ps1 -Port $AgentPort" -ForegroundColor Yellow
      Write-Host "  or check: netstat -ano | findstr `":$AgentPort`"" -ForegroundColor Yellow
      Stop-Process -Id $gaeactorProcess.Id -Force -ErrorAction SilentlyContinue
      exit 1
    }
  } catch { }
}

# ── Step 3: Start runtime-agent ────────────────────────────

Write-Host ""
Write-Host "[3/3] Starting runtime-agent..." -ForegroundColor Gray

$env:GAEACTOR_CONTROL_PLANE_URL = $gaeactorUrl
$env:RUNTIME_AGENT_LLM_PROVIDER    = "openai-compatible"
$env:RUNTIME_AGENT_LLM_BASE_URL    = $LlmBaseUrl
$env:RUNTIME_AGENT_LLM_API_KEY     = $ApiKey
$env:RUNTIME_AGENT_LLM_PLANNER_MODEL  = $PlannerModel
$env:RUNTIME_AGENT_LLM_REVIEWER_MODEL = $ReviewerModel
$env:PORT = "$AgentPort"

Write-Host ""
Write-Host "  >>> 指挥室:  http://127.0.0.1:${AgentPort}/runtime/command-center" -ForegroundColor Cyan
Write-Host ""

Write-Host "Press Ctrl+C to stop all services." -ForegroundColor Green
Write-Host ""

# Cleanup handler
$cleanup = {
  Write-Host ""
  Write-Host "Shutting down gaeactor-cli (PID $($gaeactorProcess.Id))..." -ForegroundColor Gray
  Stop-Process -Id $gaeactorProcess.Id -Force -ErrorAction SilentlyContinue
  Write-Host "Done." -ForegroundColor Green
}

try {
  npm run demo:air-strike
  if ($?) { & $cleanup }
} catch {
  Write-Host "runtime-agent exited with error: $_" -ForegroundColor Red
} finally {
  & $cleanup
}
