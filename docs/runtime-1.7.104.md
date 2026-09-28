# Skyrim Steam 1.7.104 compatibility evidence

Inspected locally on 24 September 2026. This is an offline executable audit, **not an in-game test**.

## Executable

- File/product version: `1.7.104.0`
- SHA-256: `846efccf0c1374d71f892907f46549560f2fcb0a75cb87a3eed438baa0f1402f`
- PE timestamp: `0x6a8c7046`
- Preferred image base: `0x140000000`

All addresses below are relative to the module base (RVAs), so ASLR does not change the checks.

## Audio checks

The executable imports `X3DAudioCalculate` from `X3DAudio1_7.dll` at IAT RVA `0x17c8c28`.

The MSVC RTTI type descriptor for `BSXAudio2GameSound` is at `0x2166148`. Its primary complete-object locator is at `0x1c3ddf0`; the primary vtable is at `0x1a21110`.

| Member | Slot | Function RVA | Evidence |
|---|---:|---:|---|
| UpdateEmitterPosition | 0x0D | 0xCD9B60 | Passes object + 0x168 as the X3DAudio emitter and object + 0x130 as DSP settings |
| Update | 0x0E | 0xCDA120 | Calls slot 0x0D; reads source voice at +0x128 and flags at +0x5C; returns a Boolean in AL |
| SetEmitterPositionImpl | 0x0F | 0xCDA2E0 | Writes X3DAudio position at +0x188/+0x18C/+0x190 and sets position-valid bit 20 |
| IsSoundFinished | 0x02 | 0xCD5820 | Reads bit 4 of flags at +0x5C |
| PlayImpl | 0x15 | 0xCDAB70 | Reads source voice +0x128, sets playing bit 5 and clears paused bit 6 |
| SetVolumeImpl | 0x18 | 0xCDAD60 | Uses source voice +0x128 and voice SetVolume slot 0x0C |

The spatial update calls the imported X3DAudio function at RVA `0xCD9E21`, using `&sound.emitter` directly. This confirms that the two hooks can associate copied spatial data with a sound by emitter address. The engine restores the emitter position after spatial calculations; copying the actual listener/emitter values inside the calculation hook avoids depending on that temporary coordinate conversion.

The plugin still obtains the sound vtable from Address Library. On 1.7.104 it checks that the relocated vtable and both update slots match this audit, and checks the Update entry bytes before installing any hooks. A mismatched mapping or an already-replaced audio update slot disables installation with a log message. These guards do not prove every engine layout or mod combination safe.

## Dependencies

- [SKSE64 2.3.1 Steam](https://skse.silverlock.org/) explicitly targets 1.7.104.
- [Address Library All in One v13](https://www.nexusmods.com/skyrimspecialedition/mods/32444?tab=files) includes `versionlib-1-7-104-0.bin`.
- The pinned CommonLibSSE-NG revision includes the `RUNTIME_SSE_1_7_104` constant and newer Address Library format handling.

Live verification of UI/renderer access, resolved Address Library IDs, sound coverage, and actual visual alignment is still required. No game executable bytes or game assets are redistributed.
