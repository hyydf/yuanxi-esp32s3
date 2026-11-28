#requires -Version 5.1
<#
  Flash the ESP32-S3 Yuanxi firmware.

  Examples:
    .\flash.ps1                     # auto-detect the port and flash
    .\flash.ps1 -Port COM7          # explicit port
    .\flash.ps1 -Monitor            # flash, then open the serial monitor
    .\flash.ps1 -Full               # flash the merged image from 0x0000
#>
[CmdletBinding()]
param(
  [string]$Port = '',
  [switch]$Monitor,
  [switch]$Full,
  [switch]$Erase
)

$ErrorActionPreference = 'Stop'
$root = $PSScriptRoot

$env:PLATFORMIO_CORE_DIR = Join-Path $root 'toolchain\pio-core'
$env:TMP  = Join-Path $root 'toolchain\tmp'
$env:TEMP = $env:TMP

$python = Join-Path $root 'toolchain\venv\Scripts\python.exe'
if (-not (Test-Path -LiteralPath $python)) {
  throw 'No project Python environment found. Run .\setup.ps1 first.'
}

function Resolve-Port {
  param([string]$Requested)
  if ($Requested) { return $Requested }
  $candidates = [System.IO.Ports.SerialPort]::GetPortNames() | Where-Object { $_ -ne 'COM1' }
  if (-not $candidates) {
    throw 'No serial port found. Plug in the board, or pass -Port COMx explicitly.'
  }
  if ($candidates.Count -gt 1) {
    Write-Host 'Multiple ports found:'
    $candidates | ForEach-Object { Write-Host "  $_" }
  }
  return $candidates[-1]
}

Push-Location $root
try {
  if ($Full) {
    $esptool = Get-ChildItem (Join-Path $env:PLATFORMIO_CORE_DIR 'packages') -Recurse -Filter 'esptool.exe' |
               Select-Object -First 1
    $image = Join-Path $root 'release\yuanxi_full_16MB.bin'
    if (-not (Test-Path -LiteralPath $image)) { throw 'release\yuanxi_full_16MB.bin missing, run build.ps1 first' }
    $target = Resolve-Port $Port
    Write-Host "== flashing merged image to $target =="
    $eraseArgs = @()
    if ($Erase) { $eraseArgs = @('erase_flash') ; & $esptool.FullName --chip esp32s3 --port $target @eraseArgs }
    & $esptool.FullName --chip esp32s3 --port $target --baud 921600 write_flash 0x0 $image
    if ($LASTEXITCODE -ne 0) { throw 'flash failed' }
  } else {
    $target = Resolve-Port $Port
    Write-Host "== flashing app to $target =="
    # Build only. PlatformIO's default ESP32 upload also writes boot_app0.bin
    # at 0xe000, which lands inside this project's NVS partition (0x9000-
    # 0x15000) and wipes saved settings. Write the app and OTA slots directly.
    & $python -m platformio run
    if ($LASTEXITCODE -ne 0) { throw 'build failed' }

    $firmware = Join-Path $root '.pio\build\esp32s3\firmware.bin'
    $esptool = Get-ChildItem (Join-Path $env:PLATFORMIO_CORE_DIR 'packages') -Recurse -Filter 'esptool.exe' |
               Select-Object -First 1
    if (-not (Test-Path -LiteralPath $firmware)) { throw 'firmware.bin missing after build' }
    if (-not $esptool) { throw 'esptool.exe not found' }

    # The factory slot plus both OTA slots, so a stale otadata entry cannot
    # boot old firmware after a serial upload.
    & $esptool.FullName --chip esp32s3 --port $target --baud 921600 write_flash `
      0x20000 $firmware 0x320000 $firmware 0x620000 $firmware
    if ($LASTEXITCODE -ne 0) { throw 'flash failed' }
  }

  if ($Monitor) {
    $target = Resolve-Port $Port
    & $python -m platformio device monitor --port $target --baud 115200
  }
} finally {
  Pop-Location
}
