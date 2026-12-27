# Makes a separate playable copy of Calypso without copying the big game folder.
# The original folder is only read, never written.
param(
    [Parameter(Mandatory = $true)][string]$Original,
    [Parameter(Mandatory = $true)][string]$Copy,
    [string]$LauncherDir = ''
)

$ErrorActionPreference = 'Stop'
$Original = (Resolve-Path -LiteralPath $Original).Path.TrimEnd('\')
if (-not (Test-Path -LiteralPath (Join-Path $Original 'Calypso.exe'))) {
    throw "Original is not a Calypso folder: $Original"
}
$Copy = [System.IO.Path]::GetFullPath($Copy).TrimEnd('\')
if ($Copy.Equals($Original, [System.StringComparison]::OrdinalIgnoreCase)) {
    throw 'Copy must be a different folder from Original.'
}
if (Test-Path -LiteralPath $Copy) {
    if ((Get-ChildItem -LiteralPath $Copy -Force | Measure-Object).Count -gt 0) {
        throw "Copy folder already exists and is not empty: $Copy"
    }
} else {
    New-Item -ItemType Directory -Path $Copy | Out-Null
}

function Copy-Dir([string]$Name) {
    $from = Join-Path $Original $Name
    if (Test-Path -LiteralPath $from) {
        Copy-Item -LiteralPath $from -Destination (Join-Path $Copy $Name) -Recurse -Force
    }
}

foreach ($d in 'engine', 'setup', 'updates', 'newcars', 'othercars', 'cache', 'saves', 'designs', 'licenses', 'ui') {
    if ($d -eq 'ui' -and $LauncherDir) { continue }
    Copy-Dir $d
}

New-Item -ItemType Directory -Path (Join-Path $Copy 'logs') -Force | Out-Null
New-Item -ItemType Directory -Path (Join-Path $Copy 'last_match') -Force | Out-Null
New-Item -ItemType Directory -Path (Join-Path $Copy 'mods') -Force | Out-Null
foreach ($f in 'README.txt', 'balance_names.csv') {
    $p = Join-Path $Original "mods\$f"
    if (Test-Path -LiteralPath $p) { Copy-Item -LiteralPath $p -Destination (Join-Path $Copy "mods\$f") -Force }
}

foreach ($f in 'Calypso.json', 'setup.json', 'input.cfg.example', 'HOW TO START.txt') {
    $p = Join-Path $Original $f
    if (Test-Path -LiteralPath $p) { Copy-Item -LiteralPath $p -Destination (Join-Path $Copy $f) -Force }
}

if ($LauncherDir) {
    $L = (Resolve-Path -LiteralPath $LauncherDir).Path
    $exe = Get-ChildItem -LiteralPath $L -Filter 'Calypso*Moddable*.exe' -File -ErrorAction SilentlyContinue | Select-Object -First 1
    if (-not $exe) { throw "No Calypso Moddable exe in LauncherDir: $LauncherDir" }
    Copy-Item -LiteralPath $exe.FullName -Destination (Join-Path $Copy $exe.Name) -Force
    Copy-Item -LiteralPath (Join-Path $L 'ui') -Destination (Join-Path $Copy 'ui') -Recurse -Force
    Write-Host "Launcher: $($exe.Name)"
} else {
    Copy-Item -LiteralPath (Join-Path $Original 'Calypso.exe') -Destination (Join-Path $Copy 'Calypso.exe') -Force
    Write-Host 'Launcher: Calypso.exe (original; offline mods only until the engine is rebuilt)'
}

# The game folder is read-only during play. A junction shares it without copying 13 GB.
$gameLink = Join-Path $Copy 'game'
if (-not (Test-Path -LiteralPath $gameLink)) {
    cmd /c mklink /J "`"$gameLink`"" "`"$Original\game`"" | Out-Null
    if ($LASTEXITCODE -ne 0) { throw "Could not make the game junction: $gameLink" }
}

Write-Host "Ready: $Copy"
Write-Host 'The original folder was not changed.'
