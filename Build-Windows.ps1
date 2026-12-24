param([switch]$PackageOnly,[switch]$NoAsio)
$ErrorActionPreference = 'Stop'
Set-Location $PSScriptRoot
function Check-Exit($label) { if ($LASTEXITCODE -ne 0) { throw "$label failed ($LASTEXITCODE)" } }
if (!$PackageOnly) {
    $asio = if ($NoAsio) { "OFF" } else { "ON" }
    cmake -S . -B build -A x64 "-DZI_ENABLE_ASIO=$asio"
    Check-Exit 'Configure'
    cmake --build build --config Release --parallel 2
    Check-Exit 'Compile'
    ctest --test-dir build -C Release --output-on-failure
    Check-Exit 'Tests'
}
$program = Get-ChildItem 'build/ZIStudio_artefacts/Release' -Filter '*.exe' -File | Select-Object -First 1
if (!$program) { throw 'ZI Studio executable not found.' }
$pluginRoot = 'build/VocalForge_artefacts/Release/VST3'
$plugin = Get-ChildItem $pluginRoot -Filter '*.vst3' -Directory | Select-Object -First 1
if (!$plugin) { throw 'VocalForge VST3 bundle not found.' }
if (Test-Path 'dist') { Remove-Item 'dist' -Recurse -Force }
New-Item 'dist/ZI-Studio/VST3' -ItemType Directory -Force | Out-Null
Copy-Item $program.FullName 'dist/ZI-Studio/ZI Studio.exe'
Copy-Item $plugin.FullName 'dist/ZI-Studio/VST3/ZI VocalForge.vst3' -Recurse
Copy-Item README.md, Install-ZI-Studio.cmd, Install-ZI-Studio.ps1 'dist/ZI-Studio'
if (Test-Path 'build/_deps/juce-src/LICENSE.md') { Copy-Item 'build/_deps/juce-src/LICENSE.md' 'dist/ZI-Studio/JUCE-LICENSE.md' }
Compress-Archive -Path 'dist/ZI-Studio' -DestinationPath 'dist/ZI-Studio-v0.2-Windows-x64.zip'
Write-Host 'Package created: dist/ZI-Studio-v0.2-Windows-x64.zip'
