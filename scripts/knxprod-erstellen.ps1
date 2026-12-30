# Erstellt release\DmxGateway-<Version>.knxprod unter Windows.
# Voraussetzungen: ETS 5/6, OpenKNXproducer unter %USERPROFILE%\bin (oder Variable OPENKNXPRODUCER),
# OpenKNX-Bibliotheken per "python restore\restore.py" in lib\.
# Aufruf: powershell -ExecutionPolicy Bypass -File scripts\knxprod-erstellen.ps1
$ErrorActionPreference = "Stop"
$wurzel = Split-Path -Parent $PSScriptRoot
Set-Location $wurzel

$producer = $env:OPENKNXPRODUCER
if (-not $producer) { $producer = Join-Path $HOME "bin\OpenKNXproducer.exe" }
if (-not (Test-Path -PathType Leaf $producer)) { throw "OpenKNXproducer nicht gefunden: $producer" }
if (-not (Test-Path "lib\OGM-Common")) { throw "Bibliotheken fehlen, zuerst ausfuehren: python restore\restore.py" }

$conf = Get-Content -Raw "firmware\src\DmxGateway.conf.xml"
if ($conf -notmatch 'name="%DMX_ApplicationVersion%" value="([^"]+)"') { throw "ApplicationVersion nicht gefunden" }
$ziel = Join-Path $wurzel "release\DmxGateway-$($Matches[1]).knxprod"

New-Item -ItemType Directory -Force -Path "release" | Out-Null
if (Test-Path $ziel) { Remove-Item $ziel }
& $producer create --Debug -h "include\knxprod.h" -o $ziel "firmware\src\DmxGateway"
if ($LASTEXITCODE -ne 0) { throw "OpenKNXproducer meldet Fehler" }
if (-not (Test-Path $ziel)) { throw "Keine .knxprod erzeugt - ist eine ETS installiert?" }
Write-Host "Fertig: $ziel" -ForegroundColor Green
