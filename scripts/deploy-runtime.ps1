param(
    [string]$Config = "Release",
    [string]$GaeaBuildBin = "E:\Gaea\build_bin"
)

$ErrorActionPreference = "Continue"
$ScriptDir = Split-Path -Parent $MyInvocation.MyCommand.Path
$Root = Resolve-Path "$ScriptDir\.."

$BuildBin = Join-Path $Root "build_win"
$DeployBin = Join-Path $Root "deploy_bin\win64\bin"
$ThirdParty = Join-Path $Root "3rd\win64"
$QtDir = "C:\Qt\5.15.2\msvc2019_64"

Write-Host "============================================================" -ForegroundColor Cyan
Write-Host " Deploy Runtime Environment ($Config)" -ForegroundColor Cyan
Write-Host " Source build: $BuildBin" -ForegroundColor Gray
Write-Host " Target:       $DeployBin" -ForegroundColor Gray
Write-Host "============================================================" -ForegroundColor Cyan
Write-Host ""

# Ensure target exists
New-Item -ItemType Directory -Path $DeployBin -Force | Out-Null

# ==================================================================
# 1. Copy EXE + DLL from build output
# ==================================================================
Write-Host "[1/7] Build outputs ..." -ForegroundColor Cyan
$srcBin = Join-Path $BuildBin "bin\$Config"
if (Test-Path $srcBin) {
    Get-ChildItem $srcBin -Filter "*.exe" | ForEach-Object { Copy-Item $_.FullName $DeployBin -Force }
    Get-ChildItem $srcBin -Filter "*.dll" | ForEach-Object { Copy-Item $_.FullName $DeployBin -Force }
    Write-Host "  DLL/EXE copied" -ForegroundColor Gray
}

# ==================================================================
# 2. Copy LIB from build output
# ==================================================================
Write-Host "[2/7] LIB files ..." -ForegroundColor Cyan
$srcLib = Join-Path $BuildBin "lib\$Config"
$dstLib = Join-Path $Root "deploy_bin\win64\lib"
New-Item -ItemType Directory -Path $dstLib -Force | Out-Null
if (Test-Path $srcLib) {
    Get-ChildItem $srcLib -Filter "*.lib" | ForEach-Object { Copy-Item $_.FullName $dstLib -Force }
    Write-Host "  .lib copied" -ForegroundColor Gray
}

# ==================================================================
# 3. Copy third-party DLLs
# ==================================================================
Write-Host "[3/7] Third-party DLLs ..." -ForegroundColor Cyan

$thirdPartyDirs = @(
    "assimp-5.4.3\bin",
    "blosc-1.21.6\bin",
    "boost-1.84.0\lib64-msvc-14.3",
    "CGAL-6.0\bin",
    "curl-8.4.0\bin",
    "easy_profiler-v2.1.0-msvc22-win64\bin",
    "ecal-5.12.4\bin",
    "fastrtps_2.10.1\bin",
    "fftw-3.3.5-dll64",
    "FreeImage\Dist\x64",
    "gdal-3.8.0\bin",
    "geos-3.11.2\bin",
    "glew-2.1.0\bin\Release\x64",
    "glfw-3.3.8\lib-vc2022",
    "hdf5-1.14.2\bin",
    "netcdf-c-4.9.2\bin",
    "openssl-1.1.1w\bin",
    "proj-9.2.0\bin",
    "tbb-2021.9.0\bin",
    "uv-1.44.2\bin",
    "uWebSockets-20.48.0\bin",
    "zlib-1.3\bin",
    "zstd-1.5.5\bin",
    "hiredis-1.2.0\bin",
    "redis++-1.3.10\bin"
)

foreach ($dir in $thirdPartyDirs) {
    $fullPath = Join-Path $ThirdParty $dir
    if (Test-Path $fullPath) {
        Get-ChildItem $fullPath -Filter "*.dll" -ErrorAction SilentlyContinue | ForEach-Object {
            Copy-Item $_.FullName $DeployBin -Force
        }
    }
}

# Also check release/debug subdirs for geos etc.
$extraPatterns = @(
    "geos-3.11.2\lib\release\*.dll",
    "geos-3.11.2\lib\debug\*.dll",
    "boost-1.84.0\lib64-msvc-14.3\*.dll"
)
foreach ($pat in $extraPatterns) {
    $fullPat = Join-Path $ThirdParty $pat
    Get-ChildItem $fullPat -ErrorAction SilentlyContinue | ForEach-Object {
        Copy-Item $_.FullName $DeployBin -Force
    }
}

Write-Host "  3rd-party DLLs copied" -ForegroundColor Gray

# ==================================================================
# 4. Copy MSVC runtime
# ==================================================================
Write-Host "[4/7] MSVC runtime ..." -ForegroundColor Cyan
$vcRedistDlls = Get-ChildItem "C:\Windows\System32" -Filter "msvcp140*.dll" -ErrorAction SilentlyContinue
$vcRedistDlls += Get-ChildItem "C:\Windows\System32" -Filter "vcruntime140*.dll" -ErrorAction SilentlyContinue
$vcRedistDlls += Get-ChildItem "C:\Windows\System32" -Filter "concrt140*.dll" -ErrorAction SilentlyContinue
$vcRedistDlls | ForEach-Object { Copy-Item $_.FullName $DeployBin -Force }
Write-Host "  MSVC runtime copied" -ForegroundColor Gray

# ==================================================================
# 5. Organize DynaModex plugins into apps/DynaModex/
# ==================================================================
Write-Host "[5/8] DynaModex plugins ..." -ForegroundColor Cyan

$appsDynaModex = Join-Path $DeployBin "apps\DynaModex"
New-Item -ItemType Directory -Path $appsDynaModex -Force | Out-Null

# Plugin directories and their matching DLL filename prefixes
$dynaPlugins = @{
    "cognitivecluster"   = "cognitivecluster"
    "commcluster"        = "commcluster"
    "sensorcluster"      = "sensorcluster"
    "doctrinecluster"     = "DoctrineClusterService"
    "freqdist"           = "freqdist"
    "freqhopping"        = "freqhopping"
    "heightevent"        = "heightevent"
    "propagator"         = "propagator"
    "rcs"                = "rcs"
    "gaingraph"          = "gaingraph"
    "dynamics"           = "iagnt_dynamics_"
    "pathplanner"        = "iagnt_pathplanner"
    "rscheduler"         = "iagnt_rscheduler"
    "sensorfusionunit"   = "iagnt_sensorfusion"
    "vardecorator"       = "iagnt_vardecorator"
}

foreach ($plugin in $dynaPlugins.Keys) {
    $pluginDir = Join-Path $appsDynaModex $plugin
    New-Item -ItemType Directory -Path $pluginDir -Force | Out-Null

    $prefix = $dynaPlugins[$plugin]
    Get-ChildItem $DeployBin -Filter "${prefix}*.dll" -ErrorAction SilentlyContinue | ForEach-Object {
        Copy-Item $_.FullName $pluginDir -Force
    }
}
Write-Host "  DynaModex plugins organized" -ForegroundColor Gray

# ==================================================================
# 6. Copy Qt plugins and QML modules
# ==================================================================
Write-Host "[6/8] Qt plugins & QML ..." -ForegroundColor Cyan

$qtPlugins = @("platforms", "imageformats", "styles", "bearer", "iconengines", "scenegraph", "qmltooling")
foreach ($plugin in $qtPlugins) {
    $src = Join-Path $QtDir "plugins\$plugin"
    $dst = Join-Path $DeployBin $plugin
    if (Test-Path $src) {
        New-Item -ItemType Directory -Path $dst -Force | Out-Null
        Copy-Item "$src\*" $dst -Recurse -Force
    }
}

# QML modules
$qmlSrc = Join-Path $QtDir "qml"
$qmlDst = Join-Path $DeployBin "qml"
if (Test-Path $qmlSrc) {
    New-Item -ItemType Directory -Path $qmlDst -Force | Out-Null
    Copy-Item "$qmlSrc\*" $qmlDst -Recurse -Force
}
Write-Host "  Qt plugins/qml copied" -ForegroundColor Gray

# ==================================================================
# 6. Copy config + data + res from Gaea's build_bin
# ==================================================================
Write-Host "[7/8] Runtime assets (from Gaea) ..." -ForegroundColor Cyan

if (Test-Path $GaeaBuildBin) {
    $gaeaBin = Join-Path $GaeaBuildBin "bin"

    # Config files (essential for startup)
    $cfgItems = @(
        "cfg", "resources", "data", "res", "shaders",
        "fonts", "translations", "osgPlugins-3.6.5",
        "dbdata", "cacheDir", "record_dir", "logs",
        "redis-7.0.15", "iceoryx-2.0.3", "hiredis-3.0",
        "contents", "SaveMapTiles"
    )

    foreach ($item in $cfgItems) {
        $src = Join-Path $gaeaBin $item
        $dst = Join-Path $DeployBin $item
        if (Test-Path $src) {
            if ((Get-Item $src) -is [System.IO.DirectoryInfo]) {
                New-Item -ItemType Directory -Path $dst -Force | Out-Null
                Copy-Item "$src\*" $dst -Recurse -Force
            } else {
                Copy-Item $src $dst -Force
            }
        }
    }

    # Startup scripts
    Get-ChildItem $gaeaBin -Filter "*.bat" -ErrorAction SilentlyContinue | ForEach-Object {
        Copy-Item $_.FullName $DeployBin -Force
    }

    Write-Host "  Assets copied from Gaea" -ForegroundColor Gray
} else {
    Write-Host "  Gaea build_bin not found at $GaeaBuildBin" -ForegroundColor Yellow
    Write-Host "  Skipping config/data/res directories" -ForegroundColor Yellow
    Write-Host "  Copy these manually from E:\Gaea\build_bin\bin\" -ForegroundColor Yellow
}

# ==================================================================
# 7. Third-party DLL extras (D3D compiler, OpenGL fallback)
# ==================================================================
Write-Host "[8/8] Graphics extras ..." -ForegroundColor Cyan

$graphicsExtras = @(
    "C:\Windows\System32\D3Dcompiler_47.dll",
    "$QtDir\bin\opengl32sw.dll"
)
foreach ($extra in $graphicsExtras) {
    if (Test-Path $extra) {
        Copy-Item $extra $DeployBin -Force
    }
}
Write-Host "  Graphics extras copied" -ForegroundColor Gray

# ==================================================================
# Summary
# ==================================================================
Write-Host ""
Write-Host "============================================================" -ForegroundColor Green
Write-Host " DEPLOY COMPLETE" -ForegroundColor Green
Write-Host "============================================================" -ForegroundColor Green
Write-Host ""

$exeCount = (Get-ChildItem $DeployBin -Filter "*.exe" -ErrorAction SilentlyContinue).Count
$dllCount = (Get-ChildItem $DeployBin -Filter "*.dll" -ErrorAction SilentlyContinue).Count
$dirCount = (Get-ChildItem $DeployBin -Directory -ErrorAction SilentlyContinue).Count

Write-Host "  $exeCount executables, $dllCount DLLs, $dirCount subdirectories" -ForegroundColor Gray
Write-Host "  Runtime: $DeployBin" -ForegroundColor Gray
Write-Host ""
