#requires -Version 5.1
<#
  Build the Yuanxi ESP32-S3 firmware.

  The PlatformIO core, its packages and the Python environment all live inside
  this project so nothing depends on a system-wide installation.
#>
[CmdletBinding()]
param(
  [switch]$Clean
)

$ErrorActionPreference = 'Stop'
$root = $PSScriptRoot
$toolchainRoot = if ($env:YUANXI_TOOLCHAIN_DIR) {
  [System.IO.Path]::GetFullPath($env:YUANXI_TOOLCHAIN_DIR)
} else {
  Join-Path $root 'toolchain'
}

$env:PLATFORMIO_CORE_DIR = Join-Path $toolchainRoot 'pio-core'
$env:TMP  = Join-Path $toolchainRoot 'tmp'
$env:TEMP = $env:TMP
New-Item -ItemType Directory -Force $env:TMP | Out-Null

$python = Join-Path $toolchainRoot 'venv\Scripts\python.exe'
if (-not (Test-Path -LiteralPath $python)) {
  if ($env:YUANXI_TOOLCHAIN_DIR) {
    throw "YUANXI_TOOLCHAIN_DIR does not contain a valid venv: $toolchainRoot"
  }
  Write-Host '== creating local Python / PlatformIO environment =='
  & (Join-Path $root 'setup.ps1')
  if ($LASTEXITCODE -ne 0 -or -not (Test-Path -LiteralPath $python)) {
    throw 'Environment setup failed. Run setup.ps1 and check the error above.'
  }
}

Push-Location $root
try {
  if ($Clean) {
    & $python -m platformio run -t clean
    if ($LASTEXITCODE -ne 0) { throw "clean failed ($LASTEXITCODE)" }
  }
  & $python -m platformio run
  if ($LASTEXITCODE -ne 0) { throw "build failed ($LASTEXITCODE)" }
} finally {
  Pop-Location
}

$bin = Join-Path $root '.pio\build\esp32s3\firmware.bin'
if (Test-Path -LiteralPath $bin) {
  $size = (Get-Item -LiteralPath $bin).Length
  Write-Host ("`nfirmware.bin: {0:N0} bytes" -f $size)
  # Keep the published app image in step with the build used for packaging.
  Copy-Item -LiteralPath $bin -Destination (Join-Path $root 'release\firmware.bin') -Force
}

$node = Get-Command node.exe -ErrorAction SilentlyContinue
if ($node) {
  Write-Host '== checking embedded web UI =='
  & $node.Source (Join-Path $root 'tools\check_web_ui.js')
  if ($LASTEXITCODE -ne 0) { throw 'embedded web UI check failed' }
} else {
  Write-Warning 'Node.js not found; skipped embedded web UI syntax check'
}

Write-Host '== generating standalone web demo =='
& $python (Join-Path $root 'tools\make_web_demo.py')
if ($LASTEXITCODE -ne 0) { throw 'web demo generation failed' }

# A single merged image lets the user flash address 0x0000 with any tool.
$esptool = Get-ChildItem (Join-Path $env:PLATFORMIO_CORE_DIR 'packages') -Recurse -Filter 'esptool.exe' -ErrorAction SilentlyContinue |
           Select-Object -First 1
$merged = Join-Path $root 'release'
if ($esptool) {
  New-Item -ItemType Directory -Force $merged | Out-Null
  $build = Join-Path $root '.pio\build\esp32s3'
  $out = Join-Path $merged 'yuanxi_full_16MB.bin'

  # otadata must hold a valid entry; boot_app0.bin writes the "boot factory"
  # record that the bootloader accepts.
  $bootApp0 = Join-Path $env:PLATFORMIO_CORE_DIR 'packages\framework-arduinoespressif32\tools\partitions\boot_app0.bin'
  if (-not (Test-Path -LiteralPath $bootApp0)) { throw "boot_app0.bin missing at $bootApp0" }

  # This partition table has a factory slot, so the application is written to
  # 0x20000; the table's own offset is 0x8000.
  # This partition table puts otadata at 0x15000. Writing boot_app0.bin at the
  # Arduino default 0xe000 would overwrite the NVS partition (0x9000-0x15000).
  & $esptool.FullName --chip esp32s3 merge-bin -o $out --flash-mode dio --flash-freq 80m --flash-size 16MB `
      0x0000 (Join-Path $build 'bootloader.bin') `
      0x15000 $bootApp0 `
      0x8000 (Join-Path $build 'partitions.bin') `
      0x20000 (Join-Path $build 'firmware.bin')
  if ($LASTEXITCODE -ne 0) { throw "merged image generation failed ($LASTEXITCODE)" }
  if (Test-Path -LiteralPath $out) {
    Write-Host ("merged image: {0} ({1:N0} bytes)" -f $out, (Get-Item -LiteralPath $out).Length)
  }
} else {
  Write-Warning 'esptool.exe not found, skipped merged image'
}

Write-Host 'done'
