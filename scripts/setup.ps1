# Installs the Qt that the windows presets build against, with aqtinstall (run through uv's uvx),
# into $env:QT_ROOT, or .qt\ in the repository when QT_ROOT is not set. Does nothing when that Qt
# is already there. The Qt version is pinned here, in setup.sh and in CMakePresets.json: change
# all three together.
$ErrorActionPreference = 'Stop'

$QtVersion = '6.10.3'
$QtArch = 'win64_msvc2022_64'
$QtSubdir = 'msvc2022_64'

$root = $env:QT_ROOT
if (-not $root) { $root = Join-Path (Split-Path $PSScriptRoot -Parent) '.qt' }

$qt = Join-Path $root "$QtVersion\$QtSubdir"
if (Test-Path (Join-Path $qt 'bin\qmake.exe')) {
    Write-Host "Qt $QtVersion is already in $qt."
    exit 0
}

if (-not (Get-Command uvx -ErrorAction SilentlyContinue)) {
    throw 'uvx was not found. Install uv (https://docs.astral.sh/uv/) and run this again.'
}

Write-Host "Installing Qt $QtVersion ($QtArch) into $root"
uvx --from aqtinstall aqt install-qt windows desktop $QtVersion $QtArch --outputdir $root
if ($LASTEXITCODE -ne 0) { throw "aqtinstall failed with exit code $LASTEXITCODE." }
