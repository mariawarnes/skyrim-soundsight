param([Parameter(Mandatory=$true)][string]$GamePath)
$ErrorActionPreference = 'Stop'
$gameDirectory = (Resolve-Path -LiteralPath $GamePath).Path
$executable = Join-Path $gameDirectory 'SkyrimSE.exe'
if (-not (Test-Path -LiteralPath $executable -PathType Leaf)) { throw 'SkyrimSE.exe was not found in the specified directory.' }
$version = (Get-Item -LiteralPath $executable).VersionInfo.FileVersion
$supported = $version -in @('1.5.97.0', '1.6.1170.0', '1.7.104.0')
$libraryName = if ($version -eq '1.5.97.0') { 'version-1-5-97-0.bin' } else { 'versionlib-' + $version.Replace('.', '-') + '.bin' }
$pluginDirectory = Join-Path $gameDirectory 'Data/SKSE/Plugins'
$loader = Test-Path -LiteralPath (Join-Path $gameDirectory 'skse64_loader.exe') -PathType Leaf
$skseRuntime = Test-Path -LiteralPath (Join-Path $gameDirectory ('skse64_' + ($version -replace '\.0$', '').Replace('.', '_') + '.dll')) -PathType Leaf
$library = Test-Path -LiteralPath (Join-Path $pluginDirectory $libraryName) -PathType Leaf
$plugin = Test-Path -LiteralPath (Join-Path $pluginDirectory 'DirectionalSoundIndicator.dll') -PathType Leaf
[pscustomobject]@{
    GamePath = $gameDirectory
    GameVersion = $version
    SupportedByMod = $supported
    SKSELoaderPresent = $loader
    SKSERuntimeDLLPresent = $skseRuntime
    AddressLibraryPresent = $library
    ModDLLPresent = $plugin
    PrerequisitesPresent = $supported -and $loader -and $skseRuntime -and $library
    Note = 'File presence does not prove runtime compatibility or successful in-game loading.'
} | ConvertTo-Json
