# Offline build + test + chat (Visual Studio 2022 C++ tools and CMake).
$ErrorActionPreference = 'Stop'
Set-Location (Join-Path $PSScriptRoot '..')
cmake -S . -B build
if ($LASTEXITCODE) { exit 1 }
cmake --build build --config Release
if ($LASTEXITCODE) { exit 1 }
ctest --test-dir build -C Release --output-on-failure
if ($LASTEXITCODE) { exit 1 }
$exe = if (Test-Path build\Release\pf-chat.exe) { 'build\Release\pf-chat.exe' } else { 'build\pf-chat.exe' }
& $exe
