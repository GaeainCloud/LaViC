param(
    [string]$BuildType = "Release",
    [switch]$Clean
)

$ErrorActionPreference = "Stop"
$ScriptDir = Split-Path -Parent $MyInvocation.MyCommand.Path
$Root = Resolve-Path "$ScriptDir\.."

Write-Host "============================================================" -ForegroundColor Cyan
Write-Host " Gaeactor Windows Build & Deploy ($BuildType)" -ForegroundColor Cyan
Write-Host " Root: $Root" -ForegroundColor Gray
Write-Host "============================================================" -ForegroundColor Cyan
Write-Host ""

# ---- 1. Prerequisites ----
$errors = @()

$cmakeCmd = Get-Command cmake -ErrorAction SilentlyContinue
if (-not $cmakeCmd) { $errors += "cmake not found" }
else { Write-Host "  [OK] cmake: $($cmakeCmd.Source)" -ForegroundColor Green }

$QtPath = "C:\Qt\5.15.2\msvc2019_64\lib\cmake"
if (-not (Test-Path $QtPath)) { $errors += "Qt 5.15.2 msvc2019_64 not found: $QtPath" }
else { Write-Host "  [OK] Qt 5.15.2 msvc2019_64" -ForegroundColor Green }

$ThirdParty = Join-Path $Root "3rd\win64"
if (-not (Test-Path $ThirdParty)) { $errors += "3rd-party not found: $ThirdParty" }
else { Write-Host "  [OK] 3rd-party: $ThirdParty" -ForegroundColor Green }

$CmakeModules = Join-Path $Root "CppSharedArtifacts\cmake"
if (-not (Test-Path $CmakeModules)) { $errors += "CMake modules not found: $CmakeModules" }
else { Write-Host "  [OK] CMake modules: $CmakeModules" -ForegroundColor Green }

if ($errors.Count -gt 0) {
    Write-Host "ERRORS:" -ForegroundColor Red
    $errors | ForEach-Object { Write-Host "  $_" -ForegroundColor Red }
    exit 1
}
Write-Host ""

# ---- 2. Directory junctions ----
Push-Location $Root

$linksCreated = @()
if (-not (Test-Path "gaeactor")) {
    cmd /c "mklink /J gaeactor GaeactorEngine >nul 2>&1"
    $linksCreated += "gaeactor"
    Write-Host "  [->] junction: GaeactorEngine -> gaeactor" -ForegroundColor Gray
}
if (-not (Test-Path "DynaModex")) {
    cmd /c "mklink /J DynaModex GaeactorEngineDynaModex >nul 2>&1"
    $linksCreated += "DynaModex"
    Write-Host "  [->] junction: GaeactorEngineDynaModex -> DynaModex" -ForegroundColor Gray
}
if (-not (Test-Path "cmake")) {
    cmd /c "mklink /J cmake CppSharedArtifacts\cmake >nul 2>&1"
    $linksCreated += "cmake"
    Write-Host "  [->] junction: CppSharedArtifacts/cmake -> cmake" -ForegroundColor Gray
}

# ---- 3. Clean ----
$BuildDir = "build_win"
$BuildPath = Join-Path $Root $BuildDir
if ($Clean -and (Test-Path $BuildPath)) {
    Write-Host "  [-] cleaning: $BuildPath" -ForegroundColor Yellow
    Remove-Item -Recurse -Force $BuildPath
}
if (-not (Test-Path $BuildPath)) {
    New-Item -ItemType Directory -Path $BuildPath | Out-Null
}

$DeployPath = Join-Path $Root "deploy_bin"
if (-not (Test-Path $DeployPath)) {
    New-Item -ItemType Directory -Path "$DeployPath\win64\bin" -Force | Out-Null
    New-Item -ItemType Directory -Path "$DeployPath\win64\lib" -Force | Out-Null
    New-Item -ItemType Directory -Path "$DeployPath\win64\include" -Force | Out-Null
}

# ---- 4. CMake configure ----
Push-Location $BuildPath
Write-Host "  [..] cmake configure..." -ForegroundColor Cyan

$cmakeArgs = @(
    $Root,
    "-G", "Visual Studio 17 2022",
    "-A", "x64",
    "-DCMAKE_BUILD_TYPE=$BuildType",
    "-D3RD_PATH=$ThirdParty",
    "-DQT_PATH=$QtPath",
    "-DPLATFORM_DIR=win64",
    "-DCMAKE_DIR=$Root/cmake",
    "-DPROJECT_PATH=$Root"
)

$configOutput = & cmake @cmakeArgs 2>&1
$exitCode = $LASTEXITCODE
if ($exitCode -ne 0) {
    $configOutput | ForEach-Object { Write-Host "    $_" -ForegroundColor Gray }
    Write-Host "  [FAIL] cmake configure failed (exit=$exitCode)" -ForegroundColor Red
    Pop-Location; Pop-Location
    exit $exitCode
}
Write-Host "  [OK] cmake configure done" -ForegroundColor Green
Write-Host ""

# ---- 5. Build ----
Write-Host "  [..] building (--parallel)..." -ForegroundColor Cyan

$configFlag = "--config", $BuildType
$buildOutput = & cmake --build . @configFlag --parallel 2>&1
$exitCode = $LASTEXITCODE

$buildOutput | ForEach-Object {
    $line = $_.ToString()
    if ($line -match "error C|error LNK|fatal error|FAILED|Build succeeded") {
        Write-Host "    $_" -ForegroundColor Yellow
    }
}

if ($exitCode -ne 0) {
    Write-Host "  [FAIL] build failed (exit=$exitCode)" -ForegroundColor Red
    Write-Host "  [TIP] re-run for full output:" -ForegroundColor Gray
    Write-Host "        cd $BuildPath; cmake --build . --config $BuildType" -ForegroundColor Gray
    Pop-Location; Pop-Location
    exit $exitCode
}
Write-Host "  [OK] build done" -ForegroundColor Green
Write-Host ""

# ---- 6. Install (SDK headers) ----
Write-Host "  [..] cmake install -> deploy_bin..." -ForegroundColor Cyan

$installOutput = & cmake --install . @configFlag 2>&1
$exitCode = $LASTEXITCODE
if ($exitCode -ne 0) {
    $installOutput | ForEach-Object { Write-Host "    $_" -ForegroundColor Gray }
    Write-Host "  [WARN] install step had errors (exit=$exitCode)" -ForegroundColor Yellow
} else {
    Write-Host "  [OK] deploy_bin updated" -ForegroundColor Green
}

# ---- 7. Copy runtime artifacts ----
Write-Host "  [..] copying runtime artifacts..." -ForegroundColor Cyan

$srcBin = Join-Path $BuildPath "bin\$BuildType"
$dstBin = Join-Path $DeployPath "win64\bin"
$srcLib = Join-Path $BuildPath "lib\$BuildType"
$dstLib = Join-Path $DeployPath "win64\lib"

if (Test-Path $srcBin) {
    Get-ChildItem $srcBin -Filter "*.dll" | ForEach-Object { Copy-Item $_.FullName $dstBin -Force }
    Get-ChildItem $srcBin -Filter "*.exe" | ForEach-Object { Copy-Item $_.FullName $dstBin -Force }
    Write-Host "    DLL/EXE -> deploy_bin/win64/bin" -ForegroundColor Gray
}

if (Test-Path $srcLib) {
    Get-ChildItem $srcLib -Filter "*.lib" | ForEach-Object { Copy-Item $_.FullName $dstLib -Force }
    Write-Host "    .lib   -> deploy_bin/win64/lib" -ForegroundColor Gray
}

# ---- 8. Cleanup junctions ----
Pop-Location
Pop-Location

foreach ($link in $linksCreated) {
    $linkPath = Join-Path $Root $link
    if (Test-Path $linkPath) {
        cmd /c "rmdir `"$linkPath`" >nul 2>&1"
    }
}

# ---- 9. Summary ----
Write-Host ""
Write-Host "============================================================" -ForegroundColor Green
Write-Host " BUILD COMPLETE" -ForegroundColor Green
Write-Host "============================================================" -ForegroundColor Green

$allDlls = Get-ChildItem $dstBin -Filter "*.dll" -ErrorAction SilentlyContinue
$allExes = Get-ChildItem $dstBin -Filter "*.exe" -ErrorAction SilentlyContinue
$allLibs = Get-ChildItem $dstLib -Filter "*.lib" -ErrorAction SilentlyContinue

Write-Host "  deploy_bin/win64/bin: $($allDlls.Count) DLLs, $($allExes.Count) EXEs" -ForegroundColor Gray
Write-Host "  deploy_bin/win64/lib: $($allLibs.Count) LIBs" -ForegroundColor Gray

$mainExes = $allExes | Where-Object { $_.Name -match "gaeactor|LaViC|Runtime" } | Select-Object -First 10
if ($mainExes) {
    Write-Host "  Main executables:" -ForegroundColor Cyan
    $mainExes | ForEach-Object { Write-Host "    $($_.Name)" -ForegroundColor Gray }
}
Write-Host ""
