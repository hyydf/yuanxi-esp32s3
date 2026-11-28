#requires -Version 5.1
[CmdletBinding()]
param(
  [string]$Root = (Join-Path $PSScriptRoot '..')
)

$ErrorActionPreference = 'Stop'
$Root = [System.IO.Path]::GetFullPath($Root)

# Generic release guards. Do not put personal endpoints/identifiers in this file;
# these patterns are intentionally broad.
$patterns = @(
  'fcapp\.run',
  'netease-search-',
  'NETEASE_API_BASE\s*=\s*[''"]https?://',
  'neteaseApiBase\s*=\s*[''"]https?://',
  'C:\\Users\\',
  'sk-[A-Za-z0-9]{20,}'
)

$targets = @(
  'src',
  'docs\demo',
  'tools\make_web_demo.py',
  'tools\demo\data',
  'release\firmware.bin',
  'release\yuanxi_full_16MB.bin'
)

$files = @()
foreach ($target in $targets) {
  $path = Join-Path $Root $target
  if (-not (Test-Path -LiteralPath $path)) { continue }
  $item = Get-Item -LiteralPath $path
  if ($item.PSIsContainer) {
    $files += Get-ChildItem -LiteralPath $path -Recurse -File
  } else {
    $files += $item
  }
}

$failures = @()
foreach ($file in $files) {
  $text = [System.Text.Encoding]::ASCII.GetString([System.IO.File]::ReadAllBytes($file.FullName))
  foreach ($pattern in $patterns) {
    if ($text -match $pattern) {
      $failures += "$($file.FullName) matches /$pattern/"
    }
  }
}

if ($failures.Count -gt 0) {
  Write-Host 'Release privacy check FAILED:' -ForegroundColor Red
  $failures | ForEach-Object { Write-Host "  $_" -ForegroundColor Red }
  exit 1
}

Write-Host 'Release privacy check passed (no hardcoded personal endpoints or keys).'
exit 0