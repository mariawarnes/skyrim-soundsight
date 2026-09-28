# SoundSight — Visual Sound Indicators

An accessibility SKSE plugin for **Skyrim Special Edition / Anniversary Edition on Windows**. It draws pointed, curved sound-direction indicators around the crosshair, inspired by visual sound indicators in other games.

**First public release: 1.0.0.** Based on the 0.4.7 implementation exercised in-game on Steam 1.7.104. The latest game log confirms native icons and distant dragon cries. Release branding/packaging changes have passed the existing automated tests; older accepted runtimes remain untested. See [public installation instructions](docs/release/README-user.md), [Nexus upload guide](docs/release/UPLOAD-GUIDE.md) and `dist/SoundSight-1.0.0-Nexus` for the release files.

Version **1.0.0** retains support for **Steam 1.7.104.0**, added in 0.2.0 for the version found in the local Skyrim installation. Its audio hooks were checked against that executable; the plugin performs additional runtime checks before patching them. See `VALIDATION.md` and `docs/runtime-1.7.104.md` for the exact verification scope.

## What it shows

Version 0.4.1 replaces the category artwork with the selected set: native dragon head, plain door, single gear, water burst, jaw trap and shouting face, plus the proposed matches for the remaining categories. Licensed PNGs are embedded in the DLL; the packaged `licenses/CREDITS.md` (or source `assets/icons/CREDITS.md`) identifies their creators and CC BY 3.0 terms. The native dragon and horseshoe are read from a local cache prepared from your installed Skyrim files, and are not shipped in this ZIP.

For native icons, run the included helper once (PowerShell, no administrator needed):

```powershell
powershell.exe -NoProfile -ExecutionPolicy Bypass -File .\Prepare-NativeIcons.ps1 -GamePath 'D:\SteamLibrary\steamapps\common\Skyrim Special Edition'
```

The helper downloads checksum-verified portable FFDec 26.3.0 and Temurin JRE 21.0.12.1, reads the stock SE interface BSA, and writes two PNGs under `%LOCALAPPDATA%\DirectionalSoundIndicator\icons` and `Data/SKSE/Plugins/DirectionalSoundIndicator/icons` in your Skyrim installation. The loader checks the game-data copy first; these locally extracted files are not shipped in the ZIP. This stock HUD revision is verified; an unknown revision is rejected. If the cache is missing or unreadable, the prior custom dragon/hoof glyphs remain usable. Restart Skyrim after setup. Java and FFDec are only needed for setup, not while playing.

- Category icons that fade with their arcs, arranged around a circle: front at the top, behind at the bottom, left and right on their corresponding sides.
- An adjacent arc shows estimated sound gain using a logarithmic opacity scale, a configurable minimum opacity, and optional thickness scaling.
- No HUD text or background ring. A thicker 55%-opacity black outline follows the curved stroke and shares its intensity, expiry and tail fades. Icons and their outlines are drawn as one fading image. The curved indicator uses adjacent mesh bands to avoid overlapping transparency at its point.
- Smoothed direction and intensity, with stable selection among similar-volume sounds. Speech is restricted to known voice files; the broad dialogue-category fallback is disabled. Non-directional speech bubbles appear only while the dialogue menu is open. Player-specific footstep assets, including jumping and landing, are excluded. Nearby successive footstep/hoof events share one cue across angular sectors. This is bearing/range clustering, not actor ownership; close walkers can merge and rapid large changes in bearing can still separate.
- Adjustable size, position, opacity, threshold, sensitivity, and persistence.
- F7 toggles the HUD. The plugin hides it in paused menus, loading screens, the console, and when Skyrim loses focus.
- Light red (`#DD4A5A`) for classified combat sounds: weapons, archery, active magic, shouts, dragons, combat speech/creatures and trap warnings, regardless of who makes them. Ordinary ambient sounds stay white.

Unclassified sounds remain hidden. Colour follows the sound category and filename classification, not actor allegiance or live combat state. Non-directional dragon cries show the native dragon icon below the crosshair without inventing a direction; unlike non-directional speech, this does not require an open dialogue menu. See `docs/sound-categories.md` for classification limits.

## Accuracy and current limits

The plugin observes the game's X3DAudio spatial calculations, joins them to live `BSXAudio2GameSound` objects by emitter identity, and combines matrix gain with source-voice and master-voice gain. Direction uses the actual audio listener's orientation, not the player's movement direction. For non-positional dialogue, a speech bubble appears below the crosshair without a directional arc. Nothing changes the game's audio output.

**Intensity is a playback-gain estimate, not waveform RMS, peak loudness, decibels, or measured audibility.** A quiet passage or silence inside an actively playing audio file can still display a cue. Downstream category mixing, effects, occlusion, reverb, and audio replacement mods may make the estimate differ from what you hear. This implementation does not identify enemies or inspect nearby actors.

The runtime allowlist is **Steam 1.7.104**, **Steam 1.6.1170**, and **Steam 1.5.97**. Version 0.3.4 loaded and processed sounds on 1.7.104 according to its local log, but the current update and the older targets still need in-game validation. Original/Legendary Edition, VR, GOG, consoles, and other executable versions are rejected. Audio replacement and renderer/upscaling mods need compatibility testing. A missing X3DAudio import causes the plugin to log an error and skip installation of its hooks. On 1.7.104, changed audio update functions or a different vtable mapping also cause it to skip hook installation; check the plugin log if the HUD is absent.

## Preview

If supplied, run `build-local/IndicatorPreview.exe`. It opens a separate window with simulated moving sounds and shares the plugin's actual D3D11 HUD and tracker. F7 toggles cues; Escape closes the preview. It does not require Skyrim, SKSE, or administrator access.

## Build the plugin

1. Install Visual Studio 2022 or newer with **Desktop development with C++**, the Windows SDK, and CMake.
2. Install [vcpkg](https://github.com/microsoft/vcpkg), run its bootstrap script, and set `VCPKG_ROOT` to that checkout.
3. From a Developer PowerShell in this directory, run:

   ```powershell
   ./scripts/Build.ps1
   ```

The build downloads pinned CommonLibSSE-NG and Dear ImGui revisions. vcpkg supplies static dependencies. It runs the core tests and a hidden D3D11 rendering smoke test before packaging `dist/DirectionalSoundIndicator-1.0.0.zip`. Only the mod's install component is packaged, excluding the CommonLib SDK. The GitHub Actions workflow runs the same build on Windows; it has been provided but has not been run in this workspace.

To build only the portable tracker tests with a C++23 compiler and CMake:

```text
cmake -S . -B build-core -DDSI_BUILD_PLUGIN=OFF -DDSI_BUILD_DEMO=OFF
cmake --build build-core --config Release
ctest --test-dir build-core -C Release --output-on-failure
```

## Install after building and validating

1. Install [SKSE64](https://skse.silverlock.org/) matching your exact Skyrim executable and the matching [Address Library for SKSE Plugins](https://www.nexusmods.com/skyrimspecialedition/mods/32444). For your **Steam 1.7.104**, use **SKSE64 2.3.1 Steam** and **Address Library All in One v13** (or a later release explicitly covering 1.7.104). An Anniversary Edition DLC purchase is not required.
2. Install the generated ZIP with Mod Organizer 2 or Vortex. Disable the old version when upgrading. The mod root contains `SKSE/Plugins/DirectionalSoundIndicator.dll`, its INI, and `DirectionalSoundIndicator.categories.tsv`. For manual installation, copy all three under Skyrim's `Data/SKSE/Plugins` directory.
3. Launch through SKSE64. No ESP, Papyrus scripts, SkyUI, or save-game changes are required by this implementation.
4. Edit `Data/SKSE/Plugins/DirectionalSoundIndicator.ini` and restart Skyrim to apply changes. `CenterX`/`CenterY` are fractions of the screen; radius and scale are relative to 1080p.

For a read-only prerequisite check, run `scripts/Check-Game.ps1 -GamePath 'D:\SteamLibrary\steamapps\common\Skyrim Special Edition'`. It reports the installed game, SKSE loader, matching Address Library file, and mod DLL without changing anything. When using a mod manager's virtual file system, run it through that manager so deployed files are visible.

To uninstall, exit the game and disable/remove the mod in your mod manager. Runtime hooks do not support hot unloading.

## Required in-game acceptance checks

Before treating this as a game-tested release, test each allowed executable version:

1. Confirm `DirectionalSoundIndicator.log` in the SKSE log directory reports both installed hooks and nonzero positional calculations during gameplay.
2. Walk around a persistent sound source and rotate through 360 degrees. Confirm front, right, behind, and left in both first- and third-person cameras.
3. Check brief footsteps, spell impacts, continuous fire/water, conversation, and multiple simultaneous sources. Ensure stopped sounds expire and nothing remains after loading a save.
4. Change source/category/master volumes and distance. Verify the estimate follows gain changes; separately check silent portions of audio files to document the known limitation.
5. Pause, load, open the console, alt-tab, resize, change resolution, and toggle fullscreen. Check the overlay does not steal input or corrupt the game render state.
6. Repeat with the user's ENB, Community Shaders, upscaler, audio overhaul, and other overlays if installed. Test crowded scenes for frame/audio performance.

## Implementation notes

The audio callbacks copy values into fixed storage for at most 256 sources and use try-locks to avoid waiting on the HUD. They never retain game-object pointers for later dereferencing. The renderer merges sources into 12 angular sectors and uses the strongest signal per sector. The HUD owns an independent ImGui context, restores D3D state, and releases backbuffer references each frame for resize support.

`X3DAudioCalculate` is intercepted through Skyrim's import table. `BSXAudio2GameSound::Update` is intercepted through its relocated virtual table. `IDXGISwapChain::Present` is chained through the game's swap-chain virtual table. These hooks and the emitter identity association need runtime verification; compile/preview tests cannot prove engine compatibility.

## Sources and licensing

- [CommonLibSSE-NG](https://github.com/alandtse/CommonLibSSE-NG), revision `a898f469851c464d05137bb74b069dd234897643` (GPL-3.0-or-later).
- [Dear ImGui](https://github.com/ocornut/imgui), revision `f5befd2d29e66809cd1110a152e375a7f1981f06` (MIT).
- [Microsoft X3DAudio listener coordinate convention](https://learn.microsoft.com/en-us/windows/win32/api/x3daudio/ns-x3daudio-x3daudio_listener).

This project is GPL-3.0-or-later. Distribute corresponding source with any plugin binary. Include the third-party notices shipped in the package. This is an independent mod project, not affiliated with Bethesda.













