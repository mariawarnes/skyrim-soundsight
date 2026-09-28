param(
    [Parameter(Mandatory=$true)][string]$GamePath,
    [string]$ToolDirectory = (Join-Path $env:LOCALAPPDATA 'DirectionalSoundIndicator/tools')
)
$ErrorActionPreference = 'Stop'
# Reads the stock archive and installs locally extracted icons, never redistributing them.
$archive = Join-Path $GamePath 'Data/Skyrim - Interface.bsa'
$cache = Join-Path $env:LOCALAPPDATA 'DirectionalSoundIndicator/icons'
$work = Join-Path $ToolDirectory ('extract-' + [guid]::NewGuid().ToString('N'))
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
function Get-PortableTool([string]$Name,[string]$Url,[string]$Hash,[string]$Destination) {
    $zip=Join-Path $ToolDirectory ($Name+'.zip')
    if (-not (Test-Path -LiteralPath $zip)) {
        Write-Host "Downloading $Name for local icon extraction..."
        Invoke-WebRequest -UseBasicParsing -Uri $Url -OutFile $zip
    }
    if ((Get-FileHash -LiteralPath $zip -Algorithm SHA256).Hash -ne $Hash) { throw "$Name archive failed checksum verification." }
    Expand-Archive -LiteralPath $zip -DestinationPath $Destination -Force
}
$ffdec=Join-Path $ToolDirectory 'ffdec/ffdec.jar'
$java=Join-Path $ToolDirectory 'jre/jdk-21.0.12.1+1-jre/bin/java.exe'
Get-PortableTool 'ffdec' 'https://github.com/jindrapetrik/jpexs-decompiler/releases/download/version26.3.0/ffdec_26.3.0.zip' '35F4930EB7C380AFE66F2117F90B006DEAC0631473AD7500BB39C78F68645ECD' (Join-Path $ToolDirectory 'ffdec')
Get-PortableTool 'jre' 'https://github.com/adoptium/temurin21-binaries/releases/download/jdk-21.0.12.1%2B1/OpenJDK21U-jre_x64_windows_hotspot_21.0.12.1_1.zip' 'D35F31E712F0FCF6AC5A093EDC90204FBFF22F720BA3950BD09D331D5E621636' (Join-Path $ToolDirectory 'jre')
$export=Join-Path $work 'export'
& $java '-Djava.awt.headless=true' -jar $ffdec -zoom 6 -format sprite:png -selectid '314,332' -export sprite $export $swf
if ($LASTEXITCODE -ne 0) { throw 'Native icon export failed.' }
$dragon=Join-Path $export 'DefineSprite_314_Dragon Lairs/1.png'
$hoof=Join-Path $export 'DefineSprite_332_Stable/1.png'
if (-not (Test-Path -LiteralPath $dragon) -or -not (Test-Path -LiteralPath $hoof)) { throw 'Export did not produce both expected symbols.' }
Copy-Item -LiteralPath $dragon -Destination (Join-Path $cache 'dragon.png') -Force
Copy-Item -LiteralPath $hoof -Destination (Join-Path $cache 'hoof.png') -Force
$gameCache=Join-Path $GamePath 'Data/SKSE/Plugins/DirectionalSoundIndicator/icons'
New-Item -ItemType Directory -Force -Path $gameCache | Out-Null
Copy-Item -LiteralPath $dragon -Destination (Join-Path $gameCache 'dragon.png') -Force
Copy-Item -LiteralPath $hoof -Destination (Join-Path $gameCache 'hoof.png') -Force
Write-Host "Native icons also installed in $gameCache (local extraction only; not redistributed)."
Write-Host "Native dragon and horseshoe icons prepared in $cache. Restart Skyrim to use them."
