$ErrorActionPreference = 'Stop'
$root = Join-Path $env:LOCALAPPDATA 'Programs/ZI Studio'
$src = Join-Path $PSScriptRoot 'ZI Studio.exe'
$bundle = Join-Path $PSScriptRoot 'VST3/ZI VocalForge.vst3'
if (!(Test-Path -LiteralPath $src -PathType Leaf) -or !(Test-Path -LiteralPath $bundle -PathType Container)) { throw 'Extract the compiled Windows package, not the source archive.' }
if (Get-Process 'ZI Studio' -ErrorAction SilentlyContinue) { throw 'Close ZI Studio before installing.' }
New-Item (Join-Path $root 'VST3') -ItemType Directory -Force | Out-Null
Copy-Item -LiteralPath $src -Destination (Join-Path $root 'ZI Studio.exe') -Force
$target = Join-Path $root 'VST3/ZI VocalForge.vst3'
$stage = Join-Path $root 'VST3/VocalForge-install-stage'
if (Test-Path $stage) { Remove-Item $stage -Recurse -Force }
Copy-Item -LiteralPath $bundle -Destination $stage -Recurse -Force
if (Test-Path $target) { Remove-Item $target -Recurse -Force }
Move-Item $stage $target
Copy-Item (Join-Path $PSScriptRoot 'README.md') $root -Force
$start = Join-Path $env:APPDATA 'Microsoft/Windows/Start Menu/Programs/ZI Studio.lnk'
$sh = New-Object -ComObject WScript.Shell
$l = $sh.CreateShortcut($start); $l.TargetPath = Join-Path $root 'ZI Studio.exe'; $l.WorkingDirectory = $root; $l.Save()
Write-Host "Installed ZI Studio and bundled VocalForge in $root"
Start-Process -FilePath (Join-Path $root 'ZI Studio.exe')
