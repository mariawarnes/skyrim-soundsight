# SoundSight 1.0.6 — crash fix, dialogue option, Linux icon helper

- Fixed a crash inside d3d11 when drawing the HUD with frame generation or another swap-chain wrapper active (reported with FSR frame generation under Proton). The HUD now takes its D3D11 device from the back buffer. If drawing still faults, the HUD turns itself off for the session and logs `HUD disabled for this session` instead of closing the game.
- New `HideInDialogue` setting under `[Display]`. Set it to 1 to hide all indicators during conversations. The default 0 keeps the previous behaviour.
- Native Icon Setup now includes `prepare-native-icons-linux.py` for Linux and Steam Deck. It needs only the Python that comes with SteamOS, finds Skyrim and its Proton prefix by itself, and can fetch checksum-verified portable copies of Java and FFDec.

Existing INI files keep working; add `HideInDialogue=1` under `[Display]` to use the new option. No native-icon setup rerun required.

# SoundSight 1.0.5 — Spectre icon

Use a lightly simplified version of Lorc's Spectre for wisps/wispmothers: preserve the original flowing outline and eyes, remove the open mouth and detached flourishes. Attribution and editable SVG included.

Retains 1.0.4 simplified skull, Daedra and Falmer/hagraven icons. Audio detection, categories, colours, fades and native icons are unchanged. No native-icon setup rerun required. Reviewed at 28 px and 20 px; live-game appearance awaits user review.
