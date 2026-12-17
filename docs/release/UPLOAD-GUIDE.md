# SoundSight — Nexus upload guide

Pre-release candidate: supersedes the unpublished 1.0.0 package. Retest arrows, skeever/spider footsteps and draugr calls/magic before publication. Nothing has been uploaded.

## Page fields

- **Game:** Skyrim Special Edition
- **Title:** SoundSight — Visual Sound Indicators
- **Version:** 1.0.6
- **Summary:** Accessibility-focused visual sound cues for Skyrim: directional indicators, category icons and fading intensity. SKSE plugin with configurable HUD settings.
- **Suggested category:** User Interface
- **Suggested tags:** Accessibility, User Interface, Audio, SKSE, Quality of Life (choose available matching tags).
- **Description:** paste `Nexus-description.bbcode.txt`.
- **Requirements:** SKSE64 and Address Library for SKSE Plugins. Use the official links in the description. Native-icon setup dependencies are optional and clearly described separately.
- **Author/uploader:** your Nexus account name. Do not attribute ownership of third-party artwork or libraries to yourself.

## Files to upload separately

1. **Main Files:** `SoundSight-1.0.6.zip`. Display name: `SoundSight 1.0.6`. Description: “Main SKSE plugin. Stock Steam 1.7.104 is the tested target. Native Skyrim dragon/hoof icons require optional local setup; fallback icons are included.”
2. **Miscellaneous Files / Source:** `SoundSight-1.0.6-Source.zip`. Display name: `SoundSight 1.0.6 - Source`. Publish it alongside the binary, freely accessible on the same page, to supply corresponding GPL source. It includes pinned dependency source and build instructions, not compiled development tools.
3. **Optional Files:** `SoundSight-1.0.6-Native-Icon-Setup.zip`. Display name: `Native Skyrim Icon Setup`. Description: “Optional local extractor for Skyrim's dragon-head and horseshoe symbols. Windows: requires separately obtained FFDec and Java. Linux/Steam Deck: Python helper that can fetch checksum-verified portable copies of both. Read the included instructions; this is not a mod-manager-installable runtime mod.”

Do not upload the entire release preparation directory or nest these three ZIPs in another archive. `SHA256SUMS.txt` identifies the final archives. The security report and file manifest can be attached as documentation; do not describe them as a virus-free guarantee.

## Images

`images/SoundSight-cover.png` and `images/SoundSight-icon-key.png` are prepared for the page. They are labelled previews. The native symbols in the key require optional setup. Use actual game screenshots separately when available; do not label the simulated preview as gameplay.

## Permissions and licensing

The code and CommonLib-based plugin are GPL-3.0-or-later. Choose Nexus permission settings consistent with that licence; do not impose a blanket prohibition on code modification/redistribution or commercial use that contradicts the GPL. Preserve copyright/licence notices and provide source when redistributing binaries. The Game-icons.net artwork is CC BY 3.0 and requires attribution; other libraries retain their own notices. Bethesda artwork is not in the downloads and is not relicensed by this project. No console/other-game asset-port permission is granted by this release.

## Before making the page public

- Upload all three files separately and make the matching source available with the main binary.
- Confirm Nexus's own scan finishes and review its actual result. Local Defender results do not predict every scanning engine.
- Check the title, description, requirements, version and image captions. Do not advertise older accepted runtimes as tested.
- If Nexus flags or quarantines a file, use its support/moderation review. Do not repackage, obfuscate or instruct users to bypass antivirus to evade a result.

No exact “SoundSight” Skyrim mod collision appeared in the web searches on 25 September 2026. This is a search result, not a guarantee of name uniqueness. The short name plus functional subtitle follows the pattern used by mods such as True Directional Movement — Modernized Third Person Gameplay.

References: https://help.nexusmods.com/article/128-anti-virus-false-positives · https://help.nexusmods.com/article/117-why-has-my-mod-been-quarantined · https://help.nexusmods.com/article/28-file-submission-guidelines
