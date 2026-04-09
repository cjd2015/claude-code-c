param(
  [string]$CMakeRoot = "C:\Users\nic\Downloads\dev-tools\cmake-4.3.0-windows-x86_64",
  [string]$Generator = "Visual Studio 17 2022",
  [string]$Architecture = "x64",
  [string]$Configuration = "Debug"
)

$ErrorActionPreference = "Stop"

$cmakeExe = Join-Path $CMakeRoot "bin\cmake.exe"
if (-not (Test-Path $cmakeExe)) {
  $cmakeExe = "cmake"
}

function Invoke-Step {
  param(
    [scriptblock]$Command
  )

  & $Command
  if ($LASTEXITCODE -ne 0) {
    throw "Command failed with exit code $LASTEXITCODE"
  }
}

Write-Host "Using CMake: $cmakeExe"

Invoke-Step { python tools\generate_port_manifest.py }
Invoke-Step { & $cmakeExe -S . -B build -G $Generator -A $Architecture }
Invoke-Step { & $cmakeExe --build build --config $Configuration }

Write-Host ""
Write-Host "Smoke tests"
Invoke-Step { & ".\build\$Configuration\claude-code-c.exe" doctor }
Invoke-Step { & ".\build\$Configuration\claude-code-c.exe" status }
