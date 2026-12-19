# Validate maze layouts in level_layouts.c
# Checks: each level has 19 rows, each row is 21 chars, each level has exactly 1 P, 1 K, 1 E, 1 D
$ErrorActionPreference = "Stop"
$file = Join-Path $PSScriptRoot "..\src\levels\level_layouts.c"
$content = Get-Content $file -Raw

$levelPattern = 'static const char \*const level_(\d+)\[MAZE_ROWS\] = \{([^}]*)\};'
$levelMatches = [regex]::Matches($content, $levelPattern, 'Singleline')

$allOk = $true
foreach ($m in $levelMatches) {
    $levelNum = $m.Groups[1].Value
    $body = $m.Groups[2].Value
    $rowMatches = [regex]::Matches($body, '"([^"]*)"')
    $rows = @()
    foreach ($rm in $rowMatches) { $rows += $rm.Groups[1].Value }

    $issues = @()
    if ($rows.Count -ne 19) { $issues += "row count = $($rows.Count) (expected 19)" }

    $pCount = 0; $kCount = 0; $eCount = 0; $dCount = 0
    for ($i = 0; $i -lt $rows.Count; $i++) {
        $row = $rows[$i]
        if ($row.Length -ne 21) { $issues += "row $i length = $($row.Length) (expected 21): '$row'" }
        $pCount += ([regex]::Matches($row, 'P')).Count
        $kCount += ([regex]::Matches($row, 'K')).Count
        $eCount += ([regex]::Matches($row, 'E')).Count
        $dCount += ([regex]::Matches($row, 'D')).Count
    }
    if ($pCount -ne 1) { $issues += "P count = $pCount (expected 1)" }
    if ($kCount -ne 1) { $issues += "K count = $kCount (expected 1)" }
    if ($eCount -ne 1) { $issues += "E count = $eCount (expected 1)" }
    if ($dCount -ne 1) { $issues += "D count = $dCount (expected 1)" }

    if ($issues.Count -eq 0) {
        Write-Host "Level $levelNum : OK"
    } else {
        $allOk = $false
        Write-Host "Level $levelNum : FAIL"
        foreach ($iss in $issues) { Write-Host "    $iss" }
    }
}

if ($allOk) { Write-Host "ALL PASS"; exit 0 }
else { Write-Host "HAS ERRORS"; exit 1 }
