#requires -Version 5.1
<#
  Create the repository-local Python environment and install PlatformIO.
  The large toolchain directory is intentionally excluded from the public
  source archive; build.ps1 creates it on first use.
#>
[CmdletBinding()]
param()

$ErrorActionPreference = 'Stop'
$root = $PSScriptRoot
$venv = Join-Path $root 'toolchain\venv'
$python = Join-Path $venv 'Scripts\python.exe'

New-Item -ItemType Directory -Force (Join-Path $root 'toolchain') | Out-Null
New-Item -ItemType Directory -Force (Join-Path $root 'toolchain\tmp') | Out-Null

if (-not (Test-Path -LiteralPath $python)) {
  $launcher = Get-Command py.exe -ErrorAction SilentlyContinue
  if ($launcher) {
    & $launcher.Source -3 -m venv $venv
  } else {
    $systemPython = Get-Command python.exe -ErrorAction SilentlyContinue
    if (-not $systemPython) {
      throw 'Python 3.10+ was not found. Install Python and enable "Add Python to PATH".'
    }
    & $systemPython.Source -m venv $venv
  }
  if ($LASTEXITCODE -ne 0) { throw "Python venv creation failed ($LASTEXITCODE)" }
}

& $python -m platformio --version *> $null
if ($LASTEXITCODE -ne 0) {
  & $python -m pip install 'platformio==6.2.0'
  if ($LASTEXITCODE -ne 0) { throw "PlatformIO installation failed ($LASTEXITCODE)" }
}

Write-Host 'Environment ready: toolchain\venv'
