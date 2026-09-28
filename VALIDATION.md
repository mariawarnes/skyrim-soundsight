# Validation — 24 September 2026

## Executed locally

- Compiled the portable tracker tests with Zig 0.14.1's C++ compiler on Windows x64.
- All 20 checks passed: cardinal bearings, vertical direction, listener rotation, nonfinite input, matrix gain, invalid matrix dimensions, intensity mapping, merging, fading, expiry, mute, toggling, reset, and bounded storage.
- Compiled the actual D3D11/ImGui HUD into `build-local/IndicatorPreview.exe`.
- Ran the standalone preview's hidden `--smoke-test`: initialized D3D11, resized the swap chain, rendered five frames, read back the final framebuffer, and exited successfully.
- Inspected the generated preview image. This demonstrates rendering and simulated tracking only.

The local portable build is reproducible with:

```powershell
./scripts/Test-Portable.ps1 -Zig "$PWD/.tools/zig-x86_64-windows-0.14.1/zig.exe"
```

## Installed game detected after the initial preview build

- Steam Skyrim Special Edition is installed at `D:\SteamLibrary\steamapps\common\Skyrim Special Edition`.
- The installed `SkyrimSE.exe` reports file/product version **1.7.104.0**.
- No `skse64_loader.exe` or `Data/SKSE/Plugins` dependencies were found in that installation during this check.
- The official SKSE site lists **SKSE64 2.3.1** for this executable version.
- Version 0.2.0 now accepts 1.7.104 in addition to the earlier targets, with a check for SKSE64 2.3.1 and additional audio-vtable/entry guards.
- A project-local MSVC 14.44 toolchain and Windows SDK 10.0.26100 were downloaded from Microsoft. The system Visual Studio installation was not modified.

## 1.7.104 update checks

- Ran `scripts/Inspect-Runtime.py` against the installed executable. All seven checks passed: audio import, both update slots, Update entry bytes, emitter identity, DSP offset, and the call to the imported spatializer.
- Reviewed disassembly of the sound Update, spatial Update, position, finished, play, and volume functions. The relevant sound/voice offsets match the pinned CommonLib headers. See `docs/runtime-1.7.104.md` for details and the executable hash.
- The updated `src/Plugin.cpp` passed an MSVC syntax check using the real CommonLib headers and generated precompiled header.
- Ran `scripts/Check-Game.ps1`: it identifies 1.7.104 as a supported target and correctly reports the absent SKSE, Address Library, and mod DLL.
- The user requested finishing the build only, so no game files were changed and no in-game test was attempted.

## Not validated

- Loading the plugin in Skyrim: SKSE and Address Library are still absent from the installed game.
- Hook execution, emitter identity association, sound coverage, volume/category behaviour, actual game input and menus, or coexistence with other mods.
- The provided Windows GitHub Actions build has not been executed.

Follow the in-game acceptance checklist in README.md before describing the mod as game-tested.

## Completed native build

- Built version 0.2.0 as a Release Windows x64 DLL with MSVC 14.44 and static C++ runtime dependencies.
- CTest passed both targets: IndicatorTests (24 checks, including the runtime allowlist) and HudSmoke (D3D11 rendering and framebuffer readback).
- The installable experimental archive is `dist/DirectionalSoundIndicator-0.2.0.zip`. It includes the DLL, configuration, corresponding source, and dependency license notices.
- This build does not establish in-game compatibility. No game files were changed.

## Version 0.3.0 visual and category update

- Rebuilt the Windows x64 DLL with solid orange/white vector icons and intensity arcs. No urgency exclamation mark is drawn.
- All 32 core checks passed, including logarithmic intensity endpoints, cutoff, arc opacity floor, expiry, category propagation, and neutral fallback.
- Three Python category-rule tests passed (16 filename examples covering precedence, named contexts, music exclusion, and unknown fallback).
- The D3D11 smoke test passed. Also rendered and visually reviewed the icon legend and the optional thickness-scaled arcs using the actual HUD renderer.
- Indexed 77,780 of 81,606 audio filenames from local BSA directory tables. No audio payloads were extracted. These counts measure rule coverage, not classification accuracy.
- Live resource matching, classification accuracy, source-actor state, and audible intensity still require in-game validation. Ordinary speech/creature sounds do not dynamically turn orange when their source actor searches or fights; see `docs/sound-categories.md`.
- No game or Vortex deployment files were changed. The new package is `dist/DirectionalSoundIndicator-0.3.0.zip`.

## Version 0.3.1 HUD simplification

- Removed all HUD and preview text, including direction/elevation labels and counts, and removed the background ring. Legacy ShowLabels/ShowRing settings are ignored.
- Replaced the unknown-sound triangle and blunt intensity arcs with tapered, curved indicators pointing toward the source. Known category icons remain solid orange/white.
- Rebuilt the DLL; all 32 core checks and the D3D11 smoke test passed. Visually inspected a fresh framebuffer capture for the text-free, ring-free pointed-arc presentation.
- No game or Vortex files were modified. In-game testing is still pending.

## Version 0.3.2 icon revisions

- Weapon now uses two straight, pointed sword blades with crossguards; machinery uses a continuous toothed gear and central hole; splash uses separate droplets and elliptical water ripples.
- Rebuilt the DLL and preview. All 32 core checks and the D3D11 smoke test passed. Rendered and visually inspected the revised icon sheet.
- This is a visual-only update. In-game testing remains pending; no game or Vortex files were changed.

## Version 0.3.3 pointed line indicators

- Replaced filled crescents with open curved strokes. The central point is taller and wider, and both ends fade smoothly to transparent, including the black contrast outline.
- Rebuilt the DLL and preview. All 32 core checks and the D3D11 smoke test passed; inspected a fresh preview framebuffer for the larger unfilled point and fading ends.
- In-game testing remains pending. No game or Vortex deployment files were changed.

## Version 0.3.4 thicker, longer indicators

- Increased default line thickness from 2.5 to 4 scaled pixels and arc span from approximately 41 to 63 degrees, preserving the point dimensions and smooth end fading.
- Rebuilt the DLL; all 32 core checks and the D3D11 smoke test passed. Visually checked the updated preview.
- In-game testing remains pending. No game or Vortex deployment files were changed.


## Version 0.4.7 native icon paths and single-pass fades

- The user's 0.4.6 log explicitly reported 14 textures with native dragon/hoof false. Installed locally extracted native PNGs under the game's `Data/SKSE/Plugins/DirectionalSoundIndicator/icons`; the loader checks this path first, then AppData, and logs individual file attempts. Setup now writes both locations. No Bethesda artwork is included in the mod ZIP.
- Icon outlines are precomposited into each RGBA texture. Each icon now uses one draw instead of eight black copies plus a foreground copy; cue opacity is applied once. Native dark details remain but fade at the same rate as the rest of the image.
- Replaced layered polyline strokes with adjacent centre/border/antialias bands in a single miter-joined ribbon mesh. The black border no longer sits under the coloured line or darkens the inner point through repeated blending.
- All 64 core checks and both HUD smoke tests pass. A game-data-only icon loading test with LOCALAPPDATA cleared requires all 16 textures and passes. A grey-background render at full, half, 20% and 5% opacity checks 6,446 glyph/arc pixels: maximum deviation from linear fade is 1.37/255. The preview is visually inspected. In-game confirmation is still required.

## Version 0.4.6 restore light red

- Restored RGB (221,74,90), #DD4A5A, consistently for textured icons, fallback icons and arcs. Combat classification, native dragon loading and scripted roar handling are unchanged from 0.4.5.
- Incremental build and existing tracker/HUD smoke checks passed. This release changes colour only.

## Version 0.4.5 orange combat cues and scripted dragon cries

- All recognized combat categories now preserve/set urgency regardless of source allegiance; icons and arcs share orange RGB (255,154,60), #FF9A3C. Active magic file coverage expands from 26 to 124 entries, and dragon flybys are included without classifying dragonfly insects as dragons.
- The stock ESM's distant flight-roar descriptors reference filenames already in our TSV. The previous runtime discarded non-positional dragon sounds. These now get a separate non-directional dragon icon below the crosshair, without requiring dialogue or displacing speech. Exact Helgen sequence playback still requires in-game validation.
- Replaced the COM/WIC PNG-loading path with pinned LodePNG ed6fe5825c6a4fbb7f58ab35a4231c7543cd452a (zlib licence included). Both native cached PNGs decode and load in the standalone D3D11 test, which requires all 16 category textures. The prior in-game native-icon failure's exact cause is unconfirmed; new runtime diagnostics explicitly report native dragon/hoof availability. Bethesda artwork remains outside the package.
- 61 core checks, 6 Python classification test methods and D3D11 smoke/legend tests pass. The separate native-legend run passes, and the rendered scripted-roar preview shows the Skyrim dragon-head marker in orange. No game/Vortex files were modified.

## Version 0.4.4 player movement suppression and thicker outline

- Verified the deployed DLL matches 0.4.3; this was not an old-install issue. User confirmed the false running bubble is non-directional (below crosshair). Non-directional speech is now admitted only while the Dialogue Menu is open, with a render-side guard to remove stale cues immediately after it closes. Positional voices are unaffected. Non-directional scripted voices outside that menu will also be hidden.
- 532 player-specific footstep assets (including jump-up/down and landing variants) changed from Footstep to Ignored; NPC footstep paths remain. The same exclusion is enforced while loading an older TSV. This is exact stock asset filtering, not player actor ownership; a mod reusing NPC assets for the player's feet remains a limitation.
- The arc outline grows from 1.5 to 3.5 scaled pixels per side, retaining 55% relative opacity and all existing fades.
- Added 4 player/NPC path regression cases; 55 core checks, 5 Python test methods, and both D3D11 smoke tests pass. Speech filename diagnostics are bounded and emitted outside the audio callback/state lock. In-game confirmation remains required.

## Version 0.4.3 running cues and HUD contrast

- Removed the broad category-based Unknown-to-Speech conversion, a possible cause of the reported running bubble. Known voice-file mappings and WAV/XWM/FUZ aliases remain. Modded speech absent from the table will now be hidden rather than guessed.
- Successive footsteps/hooves within 45 degrees and a factor of two in listener distance use the newest event. Event start time, rather than callback time, prevents an older playing voice from restoring trailing cues. This is a spatial heuristic, not actor/source ownership; close walkers can share a cue and large bearing changes can separate it.
- Warning red changed consistently for icons and arcs to RGB (221,74,90), #DD4A5A. The arc outline is 55% of the line's alpha, 1.5 scaled pixels beyond each edge, and uses the same intensity, expiry and spatial tail fades.
- All 55 core checks and the two D3D11 smoke/legend tests passed. New regression checks cover cross-sector footsteps, event recency, independent bearings, speech preservation and expiry. Preview visually inspected; live running/speech behaviour still needs in-game verification.

## Version 0.4.2 hidden unknown cues and red action cues

- Root cause: the audio update hook unconditionally cleared urgency on every category except Trap and Fire. It also submitted unclassified sounds to the tracker, producing iconless arcs.
- Unknown/ignored sounds are now excluded before tracking; the renderer also rejects iconless categories. All classified weapon swings/impacts/clashes are red regardless of owner. Creature attack/search/alert/combat urgency is preserved. Ordinary howls/barks/idle sounds remain white; live creature combat state is not available.
- 49 core checks cover the existing geometry/tracker behaviour plus display eligibility and runtime urgency policy. Python regression cases include actual wolf attack and power-attack filenames. The shared D3D11 preview exercises weapon and creature urgency through the same policy used by the plugin.
- No new engine hooks, actor-memory accesses, or filename-table changes. In-game verification remains required.

## Version 0.4.1 selected icon artwork

- Selected dragon A, door B, machinery A, splash B, trap B and shout B; remaining categories use the proposed matches.
- Fourteen credited CC BY 3.0 PNGs are embedded in the plugin. WIC decoding happens once per D3D device initialization; drawing uses cached shader resources and generated mipmaps. Texture resources are released on HUD shutdown/device replacement.
- Native setup helper successfully read the installed stock interface BSA, verified its HUD hash, and exported the dragon and horseshoe to a local per-user cache. It did not write to Skyrim or Vortex. Native artwork is excluded from source/package assets.
- All 42 tracker checks, 4 Python category-rule tests (21 cases), and both D3D11 smoke/legend tests passed. The separate native-legend run required all 16 category textures to load and passed; its output was visually inspected.
- Icon tint and expiry use the existing opacity input. Text, ring, sound detection, smoothing and hostility behaviour are unchanged. Runtime colour samples in the legend are illustrative, not evidence of actor-hostility detection.
- Not yet tested inside Skyrim. Native extraction is supported only for the verified stock HUD revision; absent native cache retains prior vector fallback glyphs.

## Version 0.4.0 speech, smoothing, and classification corrections

- The existing 0.3.4 game log confirms hook installation and nonzero spatial,
  matched, and categorized sound updates on Skyrim 1.7.104. User testing reported
  missing speech, jitter, false hostile colours and suspicious door/bow cues.
- Added FUZ/WAV/XWM voice filename variants and a native dialogue-category
  fallback. Non-positional speech appears as a bubble below the crosshair without
  a fabricated directional arc. Speech has a separate aggregation group.
- Added 120 ms direction/intensity smoothing with shortest-angle interpolation,
  a stable-source selection preference, and short snapshot reuse on lock misses.
- Empty source-voice buffers now count as stopped. Stopped sources enter their
  fade and lose cached geometry; changed resource IDs invalidate reused geometry.
- Icons and their black outlines now use the same opacity as the indicator.
- Bow equip/idle/aim sounds are suppressed. Door matching requires an actual
  door/lever action and excludes wind/ambient loops. These are rule corrections;
  the particular cave sound has not been identified from live telemetry.
- Removed filename-only hostility inference. Actor sounds stay white because
  exact source ownership/hostility remains unresolved. Only identified trap
  warnings currently use red. This does not yet implement enemy-only colouring
  or explicit suppression based on actor death.
- Verified enemy-marker red #990033 from the installed vanilla HUD SWF's exported
  Enemy sprite (410), which places shape 409 with RGB (153, 0, 51). No SWF assets
  are included in the mod.
- Rebuilt the DLL. All 42 core checks, four Python category-rule tests (21 cases),
  and the D3D11 smoke test passed. Reviewed a rendered speech/red/fading preview.
- The updated index covers 77,942 resource paths, including 23 explicitly ignored
  bow files. Runtime aliases add coverage without distributing audio data.
- Version 0.4.0 still requires in-game retesting. No game/Vortex files were changed.
