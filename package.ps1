#requires -Version 5.1
param(
  [string]$Version = '1.3.0'
)

$ErrorActionPreference = 'Stop'
$root = $PSScriptRoot
$privacyCheck = Join-Path $root 'tools\check_release_privacy.ps1'
if (-not (Test-Path -LiteralPath $privacyCheck)) { throw "Missing release privacy check: $privacyCheck" }
& $privacyCheck -Root $root
if ($LASTEXITCODE -ne 0) { throw 'Release privacy check failed; refusing to package.' }
$dist = Join-Path $root 'dist'
$packageRootName = "yuanxi-v$Version"
$stage = Join-Path $dist $packageRootName
$zip = Join-Path $dist "$packageRootName.zip"
New-Item -ItemType Directory -Force $dist | Out-Null

function Reset-Stage([string]$path) {
  $distFull = [System.IO.Path]::GetFullPath($dist).TrimEnd('\') + '\'
  $targetFull = [System.IO.Path]::GetFullPath($path)
  if (-not $targetFull.StartsWith($distFull, [System.StringComparison]::OrdinalIgnoreCase)) {
    throw "Refusing to clear stage outside dist: $targetFull"
  }
  if (Test-Path -LiteralPath $targetFull) {
    Remove-Item -LiteralPath $targetFull -Recurse -Force
  }
  New-Item -ItemType Directory -Force $targetFull | Out-Null
}

Reset-Stage $stage

$sourceItems = @(
  '.gitignore',
  'LICENSE',
  'NOTICE.md',
  'README.md',
  'setup.ps1',
  'build.ps1',
  'flash.ps1',
  'package.ps1',
  'platformio.ini',
  'partitions.csv',
  'requirements-tools.txt',
  'boards',
  'src',
  'lib',
  'tools',
  'docs',
  'release',
  'third_party\README.md'
)

foreach ($item in $sourceItems) {
  $source = Join-Path $root $item
  if (-not (Test-Path -LiteralPath $source)) { throw "Missing release input: $item" }
  $destination = Join-Path $stage $item
  $parent = Split-Path -Parent $destination
  New-Item -ItemType Directory -Force $parent | Out-Null
  Copy-Item -LiteralPath $source -Destination $destination -Recurse -Force
}

$releaseFiles = @(
  (Join-Path $root 'release\firmware.bin'),
  (Join-Path $root 'release\yuanxi_full_16MB.bin')
)
foreach ($file in $releaseFiles) {
  if (-not (Test-Path -LiteralPath $file)) { throw "Missing firmware: $file" }
}

$hashLines = foreach ($file in $releaseFiles) {
  $hash = (Get-FileHash -Algorithm SHA256 $file).Hash
  '{0}  {1}' -f $hash, (Split-Path -Leaf $file)
}
Set-Content -LiteralPath (Join-Path $stage 'release\SHA256SUMS.txt') -Value $hashLines -Encoding ASCII

if (Test-Path -LiteralPath $zip) { Remove-Item -LiteralPath $zip -Force }
Compress-Archive -Path $stage -DestinationPath $zip -CompressionLevel Optimal

# Remove the older split packages so dist only contains one uploadable archive.
foreach ($stale in @("yuanxi-v$Version-source.zip", "yuanxi-v$Version-firmware.zip")) {
  $stalePath = Join-Path $dist $stale
  if (Test-Path -LiteralPath $stalePath) { Remove-Item -LiteralPath $stalePath -Force }
}

$packageHash = (Get-FileHash -Algorithm SHA256 $zip).Hash
Set-Content -LiteralPath (Join-Path $dist 'SHA256SUMS.txt') -Value ('{0}  {1}' -f $packageHash, (Split-Path -Leaf $zip)) -Encoding ASCII

if (Test-Path -LiteralPath $stage) { Remove-Item -LiteralPath $stage -Recurse -Force }

Write-Host ("complete package : {0}" -f $zip)
Write-Host ("checksums        : {0}" -f (Join-Path $dist 'SHA256SUMS.txt'))