param([Parameter(Mandatory=$true)][string]$Zig)
$ErrorActionPreference = 'Stop'
Set-Location -LiteralPath (Split-Path -Parent $PSScriptRoot)
if (-not (Test-Path -LiteralPath 'extern/imgui/imgui.cpp')) {
    throw 'Clone Dear ImGui v1.91.9b to extern/imgui before running this script.'
}
New-Item -ItemType Directory -Force build-local | Out-Null
& $Zig c++ -std=c++20 -Iinclude tests/IndicatorTests.cpp -o build-local/IndicatorTests.exe
if ($LASTEXITCODE -ne 0) { throw 'Tracker compilation failed.' }
& ./build-local/IndicatorTests.exe
if ($LASTEXITCODE -ne 0) { throw 'Tracker tests failed.' }
& $Zig c++ -std=c++20 -O2 -DNOMINMAX -DWIN32_LEAN_AND_MEAN -Iinclude -Iextern/imgui src/Demo.cpp src/Hud.cpp extern/imgui/imgui.cpp extern/imgui/imgui_draw.cpp extern/imgui/imgui_tables.cpp extern/imgui/imgui_widgets.cpp extern/imgui/backends/imgui_impl_dx11.cpp -ld3d11 -ldxgi -ld3dcompiler_47 -luser32 -o build-local/IndicatorPreview.exe
if ($LASTEXITCODE -ne 0) { throw 'HUD compilation failed.' }
Push-Location build-local
try {
    & ./IndicatorPreview.exe --smoke-test
    if ($LASTEXITCODE -ne 0) { throw 'D3D11 smoke test failed.' }
} finally { Pop-Location }
