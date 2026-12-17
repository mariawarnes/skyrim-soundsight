# SoundSight native Skyrim icon setup

This optional helper extracts the Skyrim dragon-head, horseshoe, giant-camp and grove markers from **your own installed game**. The mod uses custom fallback icons until these are available. Bethesda images, Java and FFDec are not bundled with this download.

Two helpers are included: `Prepare-NativeIcons-Offline.ps1` for Windows, and `prepare-native-icons-linux.py` for Linux and Steam Deck (see [Linux and Steam Deck](#linux-and-steam-deck)). The Windows helper has no network operations. Neither helper changes antivirus settings or runs on mod installation. It verifies the stock HUD revision before exporting the four known symbols. It supports the stock SE HUD hash documented in the script; an unknown revision is rejected rather than extracting unrelated art.

## Prepare the tools

Download and extract the tools yourself from their official releases:

- FFDec 26.3.0 portable ZIP: https://github.com/jindrapetrik/jpexs-decompiler/releases/tag/version26.3.0
- Temurin Java 21 JRE, Windows x64: https://adoptium.net/temurin/releases/?version=21

The tested JRE was 21.0.52.1+1. Neither tool is needed during gameplay. Their licences remain with their official downloads. Do not get the tools from repack sites.

## Run once

Close Skyrim. Review the readable PowerShell helper, then run it from PowerShell, substituting your actual paths:

```powershell
& '.\Prepare-NativeIcons-Offline.ps1' -GamePath 'C:\Path\To\Skyrim Special Edition' -JavaPath 'C:\Tools\jre\bin\java.exe' -FFDecJar 'C:\Tools\ffdec\ffdec.jar'
```

It writes the icons to `Data/SKSE/Plugins/DirectionalSoundIndicator/icons` in that game installation and to `%LOCALAPPDATA%/DirectionalSoundIndicator/icons`. Only those four named PNGs are replaced; it does not edit the archive or game executable.

**MO2:** supply `-OutputDataPath 'C:\Path\To\MO2\mods\SoundSight Native Icons'` to create a separate mod folder containing `SKSE/Plugins/...`. Enable that mod. This is preferable to hiding files outside MO2's view.

**Vortex:** the default writes local game-data files. These are separate from the managed main mod; remove them manually when no longer needed, or use `-OutputDataPath` to generate a standalone folder that you manage yourself.

If Windows blocks the downloaded script, review the file and its hash; use the file's Properties > Unblock only if you trust this specific download and your organization's policy permits it. Do not disable antivirus or change machine-wide execution policies. A managed-device policy may require your administrator.

On a personal PC whose default policy is Restricted, unblocking alone is insufficient. After reviewing and unblocking this specific script, you can run it in a single PowerShell process with RemoteSigned policy:

```powershell
powershell.exe -NoProfile -ExecutionPolicy RemoteSigned -File '.\Prepare-NativeIcons-Offline.ps1' -GamePath 'C:\Path\To\Skyrim Special Edition' -JavaPath 'C:\Tools\jre\bin\java.exe' -FFDecJar 'C:\Tools\ffdec\ffdec.jar'
```

This does not persist a policy change and does not override Group Policy. If your device policy still blocks it, use the fallback icons or consult your administrator.

Restart Skyrim through SKSE. The plugin log should report `native dragon=true, native hoof=true`. It also logs the attempted paths if loading fails.

## Linux and Steam Deck

The PowerShell helper does not run under Linux, so use `prepare-native-icons-linux.py`. It needs only the Python 3 that comes with SteamOS. It finds Skyrim in any Steam library, including an SD card, and its Proton prefix.

1. On a Steam Deck, switch to Desktop Mode (Steam menu > Power > Switch to Desktop). Close Skyrim.
2. Extract this ZIP, for example to `Downloads/SoundSight-Native-Icon-Setup`.
3. Open Konsole and run:

   ```bash
   python3 ~/Downloads/SoundSight-Native-Icon-Setup/prepare-native-icons-linux.py
   ```

4. If Java and FFDec are not found, the helper offers to download the same tested versions from their official GitHub releases into `~/.cache/SoundSight/tools`. These are portable copies, about 70 MB, checked against pinned SHA-256 hashes, and nothing is installed system-wide. Answer `y`. To stay offline, pass your own copies with `--java /path/to/java --ffdec-jar /path/to/ffdec.jar`.
5. Return to Game Mode and start Skyrim through SKSE as usual.

The icons are written to the game's `Data/SKSE/Plugins/DirectionalSoundIndicator/icons` and to the prefix's `AppData/Local/DirectionalSoundIndicator/icons`. Options:

- `--game-path '/path/to/Skyrim Special Edition'` if Skyrim is not found automatically.
- `--output-data-path '/path/to/MO2/mods/SoundSight Native Icons'` to create a separate MO2 mod folder, as on Windows.
- `--prefix-local` to name the prefix's `AppData/Local` folder yourself.

Once it has finished, `~/.cache/SoundSight/tools` can be deleted.

If you place PNGs by hand instead, the file names must be exactly `dragon.png`, `hoof.png`, `giant.png` and `nature.png`.

## Remove generated icons

With Skyrim closed, remove the dedicated `SKSE/Plugins/DirectionalSoundIndicator/icons` folder from the output location, plus `%LOCALAPPDATA%/DirectionalSoundIndicator/icons` if no longer wanted. Do not delete the general SKSE/Plugins directory. Keep the locally extracted icons out of redistributed mod ZIPs.
