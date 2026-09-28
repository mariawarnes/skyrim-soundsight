param([string]$VcpkgRoot = $env:VCPKG_ROOT)
$ErrorActionPreference = 'Stop'
$projectRoot = Split-Path -Parent $PSScriptRoot
Set-Location -LiteralPath $projectRoot
if (-not (Get-Command cmake -ErrorAction SilentlyContinue)) { throw 'Install Visual Studio Desktop development with C++ (including CMake), then run this from a Developer PowerShell.' }
if (-not $VcpkgRoot -or -not (Test-Path -LiteralPath "$VcpkgRoot/scripts/buildsystems/vcpkg.cmake")) { throw 'Set VCPKG_ROOT to an installed vcpkg checkout.' }
cmake -S . -B build -A x64 "-DCMAKE_TOOLCHAIN_FILE=$VcpkgRoot/scripts/buildsystems/vcpkg.cmake" -DVCPKG_TARGET_TRIPLET=x64-windows-static
if ($LASTEXITCODE -ne 0) { throw 'CMake configuration failed.' }
cmake --build build --config Release --parallel
if ($LASTEXITCODE -ne 0) { throw 'Compilation failed.' }
ctest --test-dir build -C Release --output-on-failure
if ($LASTEXITCODE -ne 0) { throw 'Tests failed; package not created.' }
& (Join-Path $PSScriptRoot 'Package.ps1') -BuildDirectory build -Configuration Release
