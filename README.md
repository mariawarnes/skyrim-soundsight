# SoundSight — Visual Sound Indicators

An accessibility mod for Skyrim Special Edition on Windows. SoundSight adds curved HUD indicators showing the direction, category and estimated intensity of recognised sounds.

## Source for Nexus review

Each release tag preserves the contents of the corresponding source archive uploaded to Nexus, including its original documentation. Later documentation corrections on `main` do not change those snapshots.

**1.0.6** (current)

- [Exact 1.0.6 source](https://github.com/mariawarnes/skyrim-soundsight/tree/v1.0.6)
- [1.0.6 build instructions](https://github.com/mariawarnes/skyrim-soundsight/blob/v1.0.6/SOURCE-BUILD.md)
- [1.0.6 release and downloads](https://github.com/mariawarnes/skyrim-soundsight/releases/tag/v1.0.6), built by the [release workflow](.github/workflows/release-build.yml)
- Native-icon helpers: [Windows](https://github.com/mariawarnes/skyrim-soundsight/blob/v1.0.6/scripts/Prepare-NativeIcons-Offline.ps1), [Linux / Steam Deck](https://github.com/mariawarnes/skyrim-soundsight/blob/v1.0.6/scripts/prepare-native-icons-linux.py)

```text
6b072442fae0374a9e924d22b620b0a80f301ce453fb3602a342caaf04c76b9d  SoundSight-1.0.6.zip
6a5e13cc0a30bef17176246040b8b046056a5a544c422271042e0f81cf1f67bf  SoundSight-1.0.6-Source.zip
855a527dd7e865829b2bdb5934f4d802dbece42a94549682f559f41db226e042  SoundSight-1.0.6-Native-Icon-Setup.zip
```

**1.0.5**

- [Exact 1.0.5 source](https://github.com/mariawarnes/skyrim-soundsight/tree/v1.0.5)

```text
304ad41f4341915048c7695a2ed7fb215a7fb0a13a7cd624abfba6514f292b41  SoundSight-1.0.5-Source.zip
```

The 1.0.5 source archive omits `vendor/CommonLibSSE-NG/.clang-format`, which CommonLibSSE-NG's CMake requires. Restore that file from upstream commit `a898f469` to build it, or use 1.0.6.

GitHub-generated source archives have different archive bytes and hashes. The tags preserve the extracted files.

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

The optional helpers read the user's own stock Skyrim interface archive and extract dragon, hoof, giant and grove icons using Java and FFDec. Neither modifies the original game archive. The Windows helper performs no network operations and uses separately installed tools. The Linux / Steam Deck helper (`prepare-native-icons-linux.py`) can instead download pinned, checksum-verified portable copies of Java and FFDec after asking. Read the optional Native Icon Setup download's README before running either. Native game assets, Java and FFDec are not included in this repository. Fallback artwork is available without this step.

The older `Prepare-NativeIcons.ps1` script is retained in the historical source snapshot; the separate Nexus helper uses `Prepare-NativeIcons-Offline.ps1`.

## Licensing and credits

Code is GPL-3.0-or-later; see [LICENSE](LICENSE), [COPYING](COPYING) and included dependency notices. Game-icons.net artwork is CC BY 3.0; see [icon credits](assets/icons/CREDITS.md) for creators and adaptations. Bethesda artwork is extracted locally and is not distributed or relicensed here.

The mod was developed with OpenAI Codex-generated code and implementation assistance, guided by the author's design decisions and in-game testing. Third-party artwork is credited separately.
