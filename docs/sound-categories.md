# Sound icons and classification (0.4.5)

Icons fade by exactly the same intensity/expiry amount as their arcs. The curved
stroke ends have an additional spatial fade. There is no text or background ring.

Warning cues now use light red `#DD4A5A` regardless of source allegiance. Weapons, archery, active magic, shouts and dragons are light red, as are combat-tagged speech/creature sounds and traps. Ordinary ambient sound categories remain white. Unclassified sounds remain hidden. Native artwork is read from the local cache; no Bethesda images are shipped.

| Icon | Sound |
| --- | --- |
| Speech bubble | Speech from known voice files |
| Paw | Creature vocalizations |
| Native dragon head | Dragon roars and wingbeats |
| Crossed swords | Weapon swings, impacts and clashes |
| Bow and arrow | Bow draws, firing/release, arrow impacts |
| Glowing hand | Spell charging and casting |
| Shouting face | Shouts |
| Jaw trap | Trap clicks and triggers (light red) |
| Flame | Fire traps (light red); campfires/braziers/fireplaces (white) |
| Footprints | Footsteps |
| Horseshoe | Hooves |
| Cart wheel | Carts and wagons |
| Door | Door/lever actions, excluding wind/ambient loops |
| Gear | Dwarven machinery |
| Water drop | Rivers and waterfalls |
| Splash | Splashes |

The 0.4.1 selection is A/B/A/B/B/B in the six-row comparison. Dragon and hoof use locally prepared native artwork; all other categories use credited Game-icons.net PNGs embedded in the DLL. Native-cache setup and fallback behaviour are documented in README.md. Only artwork/rendering changed in this release; sound classification and allegiance limitations remain unchanged.

## Detection and lifecycle

The filename table is generated from BSA directory metadata without extracting
audio payloads. Speech paths receive FUZ/WAV/XWM variants during loading. The
broad dialogue sound-category fallback is disabled to prevent unknown running sounds becoming speech cues. Classification remains
heuristic; localized or modded sounds may still need mapping updates.

Speech cannot be replaced by a louder non-speech sound in the same direction.
Non-positional speech gets a bubble below the crosshair only while the dialogue menu is open, without a made-up
bearing or arc. Its gain uses source/master volume without a spatial matrix.

Bow equip, unequip, idle, ready and aiming files are explicitly ignored. Sounds
must have queued audio buffers and be playing. Stopped sounds immediately enter
the expiry fade; their cached geometry is cleared. Reused sound objects with a
different resource invalidate their prior geometry. This does not detect silent
samples within a buffered file, actor death, or ownership of a weapon.

Direction uses shortest-angle exponential smoothing. Intensity is smoothed too.
A current sector representative gets a 25% score preference to avoid repeatedly
switching between similarly loud sources. A transient audio-lock miss reuses the
last HUD snapshot for at most 100 ms instead of drawing an empty frame. Loading,
pausing and disabling clear the relevant history. Old ShowLabels/ShowRing keys are
ignored.

## Settings

Edit `Data/SKSE/Plugins/DirectionalSoundIndicator.ini`, then restart the game:

- `ArcMinOpacity=0.25`: floor for active arcs before global `Opacity` is applied.
  Expiry fading can go below this floor so stopped cues disappear smoothly.
- `ArcThicknessScaling=1`: optional second intensity cue (1.875–5 scaled pixels).
  The default `0` keeps a constant 4-pixel line thickness.
- `HideInDialogue=1`: hides all indicators while a conversation is open. The default `0`
  keeps them visible; non-directional speech then shows only during dialogue.
- `SmoothingSeconds=0.12`: time constant for direction and intensity; set 0 to disable.
- `Threshold=0.025`: hides the whole cue below the adjusted gain cutoff.
- `Sensitivity=1.0`: scales gain before the cutoff and intensity mapping.

Intensity uses `log(1 + 9 * clamp(gain, 0, 1)) / log(10)`. This makes quiet gains
more visible but does not turn gain into measured perceived loudness. The gain
still combines spatial matrix, source voice and master voice levels; no PCM/RMS
measurement or full downstream mixing measurement is performed. Icons use the same intensity, global opacity, and expiry fade as their arcs. There is no in-game settings
menu yet; these options are in the INI.

## Rebuilding the resource index

Run `python scripts/Index-Sounds.py "PATH/TO/SKYRIM/Data" config/DirectionalSoundIndicator.categories.tsv`
before packaging, or write the output directly into the installed mod's directory.
The script reads audio BSA filename tables (versions 104/105). It does not scan
loose audio files. Hand-authored TSV entries can cover other resource paths.
Columns are numeric category ID, urgency (0/1), and full resource path; see
`include/SoundCategory.h` for category IDs. Unknown IDs are ignored.





