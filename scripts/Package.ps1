param(
    [string]$BuildDirectory = 'build',
    [string]$Configuration = 'Release'
)
$ErrorActionPreference = 'Stop'
$projectRoot = Split-Path -Parent $PSScriptRoot
Set-Location -LiteralPath $projectRoot
$buildPath = (Resolve-Path -LiteralPath $BuildDirectory).Path
$packageVersion = '1.0.6'
$stagingPath = Join-Path $projectRoot ('dist/staging-' + [guid]::NewGuid().ToString('N'))
cmake --install $buildPath --config $Configuration --component DSI --prefix $stagingPath
if ($LASTEXITCODE -ne 0) { throw 'Staging failed.' }
$dll = Join-Path $stagingPath 'SKSE/Plugins/DirectionalSoundIndicator.dll'
$ini = Join-Path $stagingPath 'SKSE/Plugins/DirectionalSoundIndicator.ini'
$categories = Join-Path $stagingPath 'SKSE/Plugins/DirectionalSoundIndicator.categories.tsv'
if (-not (Test-Path -LiteralPath $dll) -or -not (Test-Path -LiteralPath $ini) -or -not (Test-Path -LiteralPath $categories)) {
    throw 'Required DLL or configuration is missing; archive not created.'
}
$archive = Join-Path $projectRoot "dist/DirectionalSoundIndicator-$packageVersion.zip"
Compress-Archive -Path (Join-Path $stagingPath '*') -DestinationPath $archive -Force
Get-FileHash -LiteralPath $archive -Algorithm SHA256 | Format-List
Write-Host "Mod manager archive: $archive"







