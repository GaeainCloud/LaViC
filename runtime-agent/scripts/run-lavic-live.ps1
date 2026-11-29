<#
.SYNOPSIS
  Start the air-strike demo connected to a real LaViC control plane + real LLM.

.DESCRIPTION
  1. Configures env vars for real Gaeactor control plane and real LLM provider
  2. Runs `npm run demo:air-strike`

.PARAMETER GaeactorUrl
  URL of the running Gaeactor/LaViC control plane.
  Default: http://127.0.0.1:19088

.PARAMETER LlmBaseUrl
  OpenAI-compatible API base URL.
  Default: https://api.deepseek.com/v1

.PARAMETER PlannerModel
  LLM model name for the planner agent.
  Default: deepseek-chat

.PARAMETER ReviewerModel
  LLM model name for the reviewer agent.
  Default: deepseek-chat

.PARAMETER ApiKey
  API key for the LLM provider. If not set, reads from env:DEEPSEEK_API_KEY,
  then env:OPENAI_API_KEY.

.PARAMETER Port
  HTTP server port for the demo. Default: 8097.

.PARAMETER TickDelayMs
  Delay between ticks in ms. Default: 3000 (3s).

.EXAMPLE
  # Minimal: just point to a running Gaeactor, uses deepseek + DEEPSEEK_API_KEY
  .\scripts\run-lavic-live.ps1

.EXAMPLE
  # Custom OpenAI provider
  .\scripts\run-lavic-live.ps1 -LlmBaseUrl https://api.openai.com/v1 -ApiKey sk-xxx

.EXAMPLE
  # Fast demo with 500ms ticks
  .\scripts\run-lavic-live.ps1 -TickDelayMs 500

.ENV VARS (alternative to params)
  GAEACTOR_CONTROL_PLANE_URL
  RUNTIME_AGENT_LLM_API_KEY
  RUNTIME_AGENT_LLM_BASE_URL
  RUNTIME_AGENT_LLM_PROVIDER  (auto-set to "openai-compatible")
  RUNTIME_AGENT_LLM_PLANNER_MODEL
  RUNTIME_AGENT_LLM_REVIEWER_MODEL
#>

param(
  [string]$GaeactorUrl = "http://127.0.0.1:19088",
  [string]$HubManagerUrl = "http://127.0.0.1:19089",
  [string]$LlmBaseUrl = "https://api.deepseek.com/v1",
  [string]$PlannerModel = "deepseek-chat",
  [string]$ReviewerModel = "deepseek-chat",
  [string]$ApiKey = "",
  [int]$Port = 8097,
  [int]$TickDelayMs = 3000
)
$env:CONTROL_PLANE_HUB_MANAGER_URL = $HubManagerUrl
$env:CONTROL_PLANE_MODE = "v1"


$ErrorActionPreference = "Stop"

# ── Resolve API key ────────────────────────────────────────────
if (-not $ApiKey) {
  $ApiKey = $env:DEEPSEEK_API_KEY
}
if (-not $ApiKey) {
  $ApiKey = $env:OPENAI_API_KEY
}
if (-not $ApiKey) {
  Write-Host "ERROR: No API key provided." -ForegroundColor Red
  Write-Host "  Set -ApiKey param, or set env:DEEPSEEK_API_KEY / env:OPENAI_API_KEY" -ForegroundColor Red
  exit 1
}

# ── Set env vars for the child process ─────────────────────────
$env:GAEACTOR_CONTROL_PLANE_URL = $GaeactorUrl
$env:RUNTIME_AGENT_LLM_PROVIDER   = "openai-compatible"
$env:RUNTIME_AGENT_LLM_BASE_URL   = $LlmBaseUrl
$env:RUNTIME_AGENT_LLM_API_KEY    = $ApiKey
$env:RUNTIME_AGENT_LLM_PLANNER_MODEL  = $PlannerModel
$env:RUNTIME_AGENT_LLM_REVIEWER_MODEL = $ReviewerModel
$env:TICK_DELAY_MS = "$TickDelayMs"
$env:PORT = "$Port"

Write-Host ""
Write-Host "========================================" -ForegroundColor Cyan
Write-Host "  LaViC Live — Real Gaeactor + Real LLM" -ForegroundColor Cyan
Write-Host "========================================" -ForegroundColor Cyan
Write-Host ""
Write-Host "  Gaeactor:          $GaeactorUrl" -ForegroundColor Gray
Write-Host "  LLM Provider:      $LlmBaseUrl" -ForegroundColor Gray
Write-Host "  Planner Model:     $PlannerModel" -ForegroundColor Gray
Write-Host "  Reviewer Model:    $ReviewerModel" -ForegroundColor Gray
Write-Host "  API Key:           ****" + $ApiKey.Substring($ApiKey.Length - [Math]::Min(4, $ApiKey.Length)) -ForegroundColor Gray
Write-Host "  Port:              $Port" -ForegroundColor Gray
Write-Host "  Tick Delay:        ${TickDelayMs}ms" -ForegroundColor Gray
Write-Host ""
Write-Host "  Starting demo with LIVE LaViC + LLM..." -ForegroundColor Green
Write-Host ""

npm run demo:air-strike
