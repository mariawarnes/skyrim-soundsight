# SoundSight — Visual Sound Indicators

An accessibility mod for Skyrim Special Edition on Windows. SoundSight adds curved HUD indicators showing the direction, category and estimated intensity of recognised sounds.

## Source for Nexus review

The **v1.0.5** tag preserves the contents of the corresponding source archive uploaded to Nexus, including its original documentation. Later documentation corrections on `main` do not change that snapshot.

- [Exact 1.0.5 source](https://github.com/mariawarnes/soundsight/tree/v1.0.5)
- [1.0.5 build instructions](https://github.com/mariawarnes/soundsight/blob/v1.0.5/SOURCE-BUILD.md)
- [Optional offline native-icon extraction script](https://github.com/mariawarnes/soundsight/blob/v1.0.5/scripts/Prepare-NativeIcons-Offline.ps1)

Original source ZIP SHA-256:

```text
304ad41f4341915048c7695a2ed7fb215a7fb0a13a7cd624abfba6514f292b41  SoundSight-1.0.5-Source.zip
```

GitHub-generated source archives have different archive bytes and hashes. The tag preserves the extracted files.

## Features

- Directional arcs and category icons, with shared fading and a dark outline.
- Light red combat cues and white ordinary sound cues.
- Direction/intensity smoothing and grouping of nearby footstep events.
- Distinct creature-family symbols, including undead, Daedra and constructs.
- Player-specific footsteps and unclassified sounds suppressed.
- INI configuration for position, size, opacity, sensitivity and timing; F7 toggles the HUD. No MCM is included.
- Visual intensity independent of the player's audio volume sliders by default, so muted Effects or Footsteps do not suppress cues. `FollowAudioVolume=1` restores the audio-mix-based behaviour.

Intensity is an estimate based on game sound gain and spatial data, not measured waveform loudness. Classification follows sound paths rather than actor allegiance; modded sounds and shared assets can produce omissions or incorrect categories.

## Requirements and installation

The tested runtime is **Steam Skyrim SE 1.7.104.0**, with **SKSE64 2.3.1** and **Address Library All in One (1.7.104.0) v13**. Older accepted runtimes are experimental. This release does not support VR, GOG, consoles or Skyrim Legendary Edition.

Install the main runtime ZIP through Vortex or Mod Organizer 2 and launch Skyrim through SKSE. The source ZIP is for building/review, not a mod-manager runtime installation.

## Build

See [SOURCE-BUILD.md](SOURCE-BUILD.md) for exact dependency pins, toolchain details and tests. In Developer PowerShell with Visual Studio 2022 C++ tools, Windows SDK, CMake, Git and vcpkg installed:

```powershell
$env:VCPKG_ROOT = 'C:\path\to\vcpkg'
./scripts/Build.ps1
```

## Optional native Skyrim icons

The offline helper reads the user's own stock Skyrim interface archive and extracts dragon, hoof, giant and grove icons using separately installed Java and FFDec. It performs no network operations and does not modify the original game archive. Read the optional Native Icon Setup download's README before running it. Native game assets, Java and FFDec are not included in this repository. Fallback artwork is available without this step.

The older `Prepare-NativeIcons.ps1` script is retained in the historical source snapshot; the separate Nexus helper uses `Prepare-NativeIcons-Offline.ps1`.

## Licensing and credits

Code is GPL-3.0-or-later; see [LICENSE](LICENSE), [COPYING](COPYING) and included dependency notices. Game-icons.net artwork is CC BY 3.0; see [icon credits](assets/icons/CREDITS.md) for creators and adaptations. Bethesda artwork is extracted locally and is not distributed or relicensed here.

The mod was developed with OpenAI Codex-generated code and implementation assistance, guided by the author's design decisions and in-game testing. Third-party artwork is credited separately.
