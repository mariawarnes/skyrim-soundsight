# SoundSight optional local native-icon extraction. No network operations.
param(
    [Parameter(Mandatory=$true)][string]$GamePath,
    [Parameter(Mandatory=$true)][string]$JavaPath,
    [Parameter(Mandatory=$true)][string]$FFDecJar,
    [string]$OutputDataPath
)
$ErrorActionPreference = 'Stop'
# Reads the stock archive and installs locally extracted icons, never redistributing them.
$archive = Join-Path $GamePath 'Data/Skyrim - Interface.bsa'
$cache = Join-Path $env:LOCALAPPDATA 'DirectionalSoundIndicator/icons'
$work = Join-Path $env:LOCALAPPDATA ('DirectionalSoundIndicator/extract-' + [guid]::NewGuid().ToString('N'))
if (-not $OutputDataPath) { $OutputDataPath=Join-Path $GamePath 'Data' }
$java=(Resolve-Path -LiteralPath $JavaPath).Path
$ffdec=(Resolve-Path -LiteralPath $FFDecJar).Path
New-Item -ItemType Directory -Force -Path $work,$cache | Out-Null
$reader = [System.IO.BinaryReader]::new([System.IO.File]::OpenRead($archive))
try {
    if ($reader.ReadUInt32() -ne 0x00415342) { throw 'Not a BSA archive.' }
    if ($reader.ReadUInt32() -ne 105) { throw 'This helper requires a Skyrim SE BSA v105 archive.' }
    $folderOffset = $reader.ReadUInt32(); $flags = $reader.ReadUInt32()
    $folderCount = $reader.ReadUInt32(); $fileCount = $reader.ReadUInt32()
    $null = $reader.ReadUInt32(); $nameLength = $reader.ReadUInt32(); $null = $reader.ReadUInt32()
    if ($folderCount -gt 100000 -or $fileCount -gt 1000000 -or $nameLength -gt 100000000) { throw 'Invalid BSA table size.' }
    $reader.BaseStream.Position = $folderOffset
    $folders = for ($i=0; $i -lt $folderCount; $i++) {
        $null=$reader.ReadUInt64(); $count=$reader.ReadUInt32(); $null=$reader.ReadUInt32(); $null=$reader.ReadUInt64(); $count
    }
    $entries = [System.Collections.Generic.List[object]]::new()
    foreach ($count in $folders) {
        $folder=[Text.Encoding]::UTF8.GetString($reader.ReadBytes($reader.ReadByte())).TrimEnd([char]0)
        for ($i=0; $i -lt $count; $i++) {
            $null=$reader.ReadUInt64(); $size=$reader.ReadUInt32(); $offset=$reader.ReadUInt32()
            $entries.Add(@{Folder=$folder;Size=$size;Offset=$offset})
        }
    }
    $names=[Text.Encoding]::UTF8.GetString($reader.ReadBytes($nameLength)).Split([char]0)
    $found=$false
    for ($i=0; $i -lt $entries.Count; $i++) {
        if ($entries[$i].Folder -eq 'interface' -and $names[$i] -eq 'hudmenu.swf') {
            $entry=$entries[$i]
            $compressed=(($flags -band 4) -ne 0) -xor (($entry.Size -band 0x40000000) -ne 0)
            if ($compressed -or ($flags -band 0x100)) { throw 'Compressed/embedded-name BSA payload is not supported by this helper.' }
            $length=$entry.Size -band 0x3fffffff
            if ($length -gt 20000000) { throw 'Unexpected HUD size.' }
            $reader.BaseStream.Position=$entry.Offset
            $swf=Join-Path $work 'hudmenu.swf'
            [IO.File]::WriteAllBytes($swf,$reader.ReadBytes($length));$found=$true;break
        }
    }
    if (-not $found) { throw 'Stock hudmenu.swf was not found.' }
} finally { $reader.Dispose() }
# IDs below were verified against this stock HUD. Refuse an unknown revision rather than select unrelated art.
if ((Get-FileHash -LiteralPath $swf -Algorithm SHA256).Hash -ne '769BFF704BED92F008F949219F5AFA8F016D2F1B85A3C923869644F3FAD10188') {
    throw 'This HUD revision has not been verified. Native icons were not changed; the mod will use its fallback glyphs.'
}
$export=Join-Path $work 'export'
& $java '-Djava.awt.headless=true' -jar $ffdec -zoom 6 -format sprite:png -selectid '314,332,348,310' -export sprite $export $swf
if ($LASTEXITCODE -ne 0) { throw 'Native icon export failed.' }
$gameCache=Join-Path $OutputDataPath 'SKSE/Plugins/DirectionalSoundIndicator/icons'
New-Item -ItemType Directory -Force -Path $gameCache | Out-Null
$symbols=@{'dragon.png'='314';'hoof.png'='332';'giant.png'='348';'nature.png'='310'}
$exports=@{}
foreach($name in $symbols.Keys) {
    $folder=Get-ChildItem -LiteralPath $export -Directory | Where-Object { $_.Name -like ("DefineSprite_"+$symbols[$name]+"_*") } | Select-Object -First 1
    if(-not $folder) { throw "Missing exported symbol for $name" }
    $file=Join-Path $folder.FullName '1.png'
    if(-not (Test-Path -LiteralPath $file)) { throw "Missing exported PNG for $name" }
    $exports[$name]=$file
}
foreach($name in $exports.Keys) {
    Copy-Item -LiteralPath $exports[$name] -Destination (Join-Path $cache $name) -Force
    Copy-Item -LiteralPath $exports[$name] -Destination (Join-Path $gameCache $name) -Force
}
Write-Host "Native dragon, horseshoe, giant-camp and grove icons installed in $gameCache and $cache. Restart Skyrim. Local extraction only; do not redistribute these PNGs."
