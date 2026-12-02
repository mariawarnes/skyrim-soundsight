# SoundSight — Visual Sound Indicators

Version 1.0.5 · Pre-release candidate — creature icons awaiting in-game retest

SoundSight adds visual cues for recognized sounds in Skyrim. An icon identifies the sound type, a curved indicator shows its direction, and fading represents estimated playback gain. Light red marks combat/warning sounds regardless of who makes them; ordinary sounds are white.

## Requirements

- Skyrim Special Edition on Windows, Steam runtime **1.7.104.0**: the in-game-tested target.
- Matching **SKSE64 2.3.1**: https://skse.silverlock.org/
- **Address Library for SKSE Plugins v13**, with data for your runtime: https://www.nexusmods.com/skyrimspecialedition/mods/32444

The executable also accepts Steam 1.6.1170 and 1.5.97, but those targets have not been tested in-game. They are experimental, not verified compatibility claims. VR, GOG, Game Pass, Epic, Legendary Edition and other runtimes are not supported. Buying the Anniversary Edition DLC upgrade is not required.

## Installation and updating

1. Install the matching SKSE and Address Library first.
2. Install `SoundSight-1.0.5.zip` with Vortex or Mod Organizer 2. Disable any older Directional Sound Indicator / SoundSight version. There must be only one active plugin DLL.
3. Start Skyrim through SKSE.

Manual install: merge the archive's `SKSE` directory into Skyrim's `Data` directory. Keep the documentation and licence files. No ESP, load-order entry, Papyrus scripts or MCM is required.

Internal filenames deliberately remain `DirectionalSoundIndicator.dll`, `.ini` and `.categories.tsv`. This keeps existing configurations and diagnostics compatible. Back up a customized INI before upgrading, then compare it against the new defaults.

## Native Skyrim dragon and horseshoe icons

Bethesda artwork is **not bundled**. To use the native dragon-head map marker and horseshoe, use the separately downloadable **SoundSight Native Icon Setup** helper once. It reads your own stock interface archive and creates the two local icon files. Its README explains the tools it needs. A Linux/Steam Deck version is included alongside the Windows one.

Without native setup, the mod runs using its older custom dragon-wing and horseshoe fallback glyphs. If you already prepared native icons with a development build, you do not need to repeat setup.

For MO2, place the helper's generated `SKSE` folder in a dedicated mod and enable it. Vortex/manual users can use the default setup destination. The native cache in `%LOCALAPPDATA%/DirectionalSoundIndicator/icons` is also supported.

## Controls and settings

**F7** toggles the indicators. Change settings in `Data/SKSE/Plugins/DirectionalSoundIndicator.ini`, then restart Skyrim:

- `Scale`, `Radius`, `CenterX`, `CenterY`: size and position.
- `Opacity`, `ArcMinOpacity`: visibility.
- `SmoothingSeconds`: direction/intensity smoothing.
- `ArcThicknessScaling=1`: optional thickness cue for intensity.
- `HideInDialogue=1`: hide all indicators during conversations. Default `0` keeps them visible.
- `FollowAudioVolume=0` (default): visual cues work with muted audio sliders. Set to 1 to follow playback volume. No game audio settings are changed.
- `Threshold`, `Sensitivity`, `HoldSeconds`, `FadeSeconds`: sound sensitivity and persistence.

## What to expect

- Recognized combat sounds include weapon actions, archery, magic, shouts, dragons, combat-tagged voices/creatures and traps. Ambient cues include speech, footsteps, hooves, doors, machinery, fires, water and splashes.
- Unclassified sounds are hidden. Player-specific footstep/jump/landing assets are excluded.
- Nearby footstep events are grouped approximately; this is not actor tracking. Two close walkers may share a cue, and large bearing changes can separate them.
- A dragon cry without direction information shows an icon below the crosshair rather than a false bearing. Non-directional speech only appears while the dialogue menu is open.
- Colour follows sound classification, not actual allegiance, danger or live combat state. A noncombat line played during combat can still be white.
- Intensity is a pre-mix source/spatial-gain estimate by default (master/category mix multipliers are excluded), **not measured loudness or audibility**. Silent portions of an active sound file can still display a cue. Mixing, occlusion, effects and sound replacements can affect the match.
- Names from the stock sound archives drive classification. Mod-added/shared sound assets may require new mappings; player-footstep replacements that reuse NPC assets may appear.

ENB, Community Shaders, upscalers and other overlays have not been comprehensively compatibility-tested. SoundSight is an accessibility aid and does not guarantee detection of every audible event.

## Troubleshooting and removal

Check `Documents/My Games/Skyrim Special Edition/SKSE/DirectionalSoundIndicator.log`. Useful entries are the runtime, hook installation, `HUD icons: 23 textures` with native dragon/hoof true, and sound cue diagnostics. Share only the relevant lines after reviewing them for personal paths.

To remove: close Skyrim and disable/uninstall the mod. If you used the manual native-icon setup, remove only its `Data/SKSE/Plugins/DirectionalSoundIndicator/icons` folder and, if no longer wanted, `%LOCALAPPDATA%/DirectionalSoundIndicator/icons`. No save changes are made by this mod; hot unloading is unsupported.

## Source, artwork and security

Corresponding project and bundled dependency source is available in **SoundSight-1.0.5-Source.zip**, published alongside this download. Code is GPL-3.0-or-later; see `COPYING`, `LICENSE` and the third-party notices. Licensed icon credits are in `licenses/CREDITS.md`. Native Skyrim artwork belongs to Bethesda and is extracted locally only.

The main package contains an unsigned SKSE DLL, configuration/data files, documentation and licences. It has no launcher, installer executable, downloader or autostart component. The DLL hooks Skyrim's own audio and rendering functions; this can resemble behaviours antivirus heuristics inspect. Scan results are specific to the scanned files and engine/date, and cannot guarantee that every vendor will accept them. Never disable antivirus or add an exclusion to install this mod; use Nexus's review process if a file is flagged.

Independent mod project; not affiliated with Bethesda.

## Creature symbols (1.0.5)

Recognized creature vocalisations use skull (undead), horned head (Daedra), creature head (Falmer/hagravens), mammoth skull (giants), gear (Dwarven constructs), tree (spriggans), spirit (wisps/wispmothers), or paw (animals/trolls). Footsteps, weapons, magic and shouts retain their action categories. Filename identity is used; shared human voice files cannot identify vampires or other actor races reliably.

Native giant/tree symbols require the updated optional local extractor. Licensed fallback skull/tree icons work without it. The undead skull is a licensed pictogram: the native quest skull was too entangled with decorative lines for a clean small HUD symbol. All new licensed icons include credits. Existing muted-audio support remains the default.
