#requires -Version 5.1
<#
  Convert the bundled chinese-days JSON into a compact binary-searchable C++
  holiday table for Yuanxi.
#>
[CmdletBinding()]
param(
  [string]$Source = (Join-Path $PSScriptRoot 'data\chinese-days\chinese-days.json'),
  [string]$Output = ''
)

$ErrorActionPreference = 'Stop'
if (-not $Output) {
  $Output = Join-Path $PSScriptRoot '..\src\chinese_holidays.h'
}

$data = Get-Content -LiteralPath $Source -Raw | ConvertFrom-Json
$records = New-Object System.Collections.Generic.List[object]

function Add-HolidayRecords {
  param($Map, [bool]$Workday)
  foreach ($entry in $Map.PSObject.Properties) {
    $parts = [string]$entry.Value -split ','
    if ($parts.Count -lt 3) {
      throw "Unexpected chinese-days value for $($entry.Name): $($entry.Value)"
    }
    $dateText = [string]$entry.Name
    $date = [datetime]::ParseExact($dateText, 'yyyy-MM-dd', [Globalization.CultureInfo]::InvariantCulture)
    $records.Add([pscustomobject]@{
      Key = [int]$date.ToString('yyyyMMdd')
      Date = $dateText
      Name = $parts[1].Trim()
      Workday = $Workday
    })
  }
}

Add-HolidayRecords $data.holidays $false
Add-HolidayRecords $data.workdays $true

$sorted = $records | Sort-Object Key
$builder = New-Object System.Text.StringBuilder
[void]$builder.AppendLine('#pragma once')
[void]$builder.AppendLine()
[void]$builder.AppendLine('// Generated from chinese-days by tools/generate_chinese_holidays.ps1.')
[void]$builder.AppendLine('// 2004-2026 statutory holiday and make-up workday table.')
[void]$builder.AppendLine('struct ChineseHolidayRecord {')
[void]$builder.AppendLine('  uint32_t key;        // YYYYMMDD')
[void]$builder.AppendLine('  const char *name;')
[void]$builder.AppendLine('  bool workday;')
[void]$builder.AppendLine('};')
[void]$builder.AppendLine()
[void]$builder.AppendLine('constexpr ChineseHolidayRecord kChineseHolidayRecords[] = {')
foreach ($r in $sorted) {
  $name = $r.Name.Replace('\', '\\').Replace('"', '\"')
  [void]$builder.AppendLine(('  {{{0}UL, "{1}", {2}}},' -f $r.Key, $name, $r.Workday.ToString().ToLowerInvariant()))
}
[void]$builder.AppendLine('};')
[void]$builder.AppendLine('constexpr uint16_t kChineseHolidayRecordCount = sizeof(kChineseHolidayRecords) / sizeof(kChineseHolidayRecords[0]);')

$resolved = [IO.Path]::GetFullPath($Output)
[IO.Directory]::CreateDirectory([IO.Path]::GetDirectoryName($resolved)) | Out-Null
[IO.File]::WriteAllText($resolved, $builder.ToString(), (New-Object Text.UTF8Encoding($false)))
Write-Host "wrote $($sorted.Count) records to $resolved"
