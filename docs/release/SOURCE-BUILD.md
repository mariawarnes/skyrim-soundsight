# SoundSight 1.0.6 — corresponding source

This archive accompanies SoundSight-1.0.6.zip. It includes the project source, build and packaging scripts, configuration and sound-path data, licensed icon PNGs, embedded icon generator, tests, notices, and the dependency sources used to build the plugin. It does not include Microsoft compilers/SDKs, game binaries/assets, Java, FFDec or compiled third-party tools.

## Build

Use Windows x64, Visual Studio 2022 C++ tools / Windows SDK, CMake 3.24+ and Git. The release was built with MSVC 14.44 and Windows SDK 10.0.26100, Release, static MSVC runtime. Install vcpkg and set VCPKG_ROOT, then run `scripts/Build.ps1` from a Developer PowerShell. The manifest pins vcpkg baseline `ee12231b20c95013c6638d845d04c91559a1d1ff`; dependency acquisition may use the network. Builds are not promised byte-for-byte reproducible across toolchain versions or paths.

CMake automatically uses the supplied `vendor/CommonLibSSE-NG` and `vendor/imgui` trees. The matching vcpkg dependency sources are also provided for inspection or rebuilding; the default build uses the pinned vcpkg recipes rather than treating those copies as prebuilt packages. `vendor/vcpkg-ports` records the recipes/patches. The build-time vcpkg tool itself is separately installed.

Dependencies included:

- CommonLibSSE-NG `a898f469851c464d05137bb74b069dd234897643` — GPL-3.0-or-later. VR is disabled in this build; no proprietary OpenVR binary is needed or bundled.
- Dear ImGui `f5befd2d29e66809cd1110a152e375a7f1981f06` — MIT.
- LodePNG `ed6fe5825c6a4fbb7f58ab35a4231c7543cd452a` — zlib licence.
- fmt 12.1.0, spdlog 1.16.0, rapidcsv 8.90, DirectXMath apr2025, DirectXTK oct2025 — see their included licences. vcpkg's applied source trees are supplied.

Optional CommonLib INI/JSON/TOML/Xbyak features are disabled. Their unused libraries are not needed for this build. Headers/notices already present in CommonLib's tree are retained.

Run `ctest --test-dir build -C Release --output-on-failure` after building. Python 3 can run `python -m unittest discover -s tests -p '*Tests.py'`. `scripts/Embed-Icons.py` regenerates the embedded licensed PNG header. Native Skyrim images must be extracted locally using the optional helper; they are deliberately absent here.

To reproduce the three-file Nexus layout, `scripts/Package-Nexus.py` additionally needs the exact built vcpkg source cache plus `extern` source checkouts (as used in the development workspace). Ordinary `scripts/Build.ps1` produces a developer package directly from this source archive; no private credentials are required.

The licence grants the permissions described in GPL-3.0-or-later. Preserve all third-party notices. Native Bethesda artwork is outside that licence and is not distributed here.
