# Visualize level 2: mark cells reachable from P with '*'.
# ASCII-only. Usage: powershell -ExecutionPolicy Bypass -File tools\viz_level.ps1
param([int]$Level = 2)

$cFile = Join-Path $PSScriptRoot "..\src\levels\level_layouts.c"
$content = Get-Content $cFile -Raw -Encoding UTF8
$levels = @{}
foreach ($m in [regex]::Matches($content, 'level_(\d)\[MAZE_ROWS\]\s*=\s*\{([^}]+)\}')) {
    $idx = [int]$m.Groups[1].Value
    $rows = @([regex]::Matches($m.Groups[2].Value, '"([^"]+)"') | ForEach-Object { $_.Groups[1].Value })
    $levels[$idx] = $rows
}
$rows = $levels[$Level]
$rc = $rows.Count
$cc = $rows[0].Length

# flood fill from P
$pR = -1; $pC = -1
for ($r = 0; $r -lt $rc; $r++) {
    for ($c = 0; $c -lt $cc; $c++) { if ($rows[$r][$c] -eq 'P') { $pR = $r; $pC = $c } }
}
$visited = New-Object 'bool[,]' $rc, $cc
$queue = New-Object System.Collections.Queue
$queue.Enqueue(@($pR, $pC)); $visited[$pR, $pC] = $true
$dirs = @(@(-1,0), @(1,0), @(0,-1), @(0,1))
while ($queue.Count -gt 0) {
    $cur = $queue.Dequeue(); $r = $cur[0]; $c = $cur[1]
    foreach ($d in $dirs) {
        $nr = $r + $d[0]; $nc = $c + $d[1]
        if ($nr -ge 0 -and $nr -lt $rc -and $nc -ge 0 -and $nc -lt $cc) {
            if (-not $visited[$nr, $nc] -and $rows[$nr][$nc] -ne '#') {
                $visited[$nr, $nc] = $true; $queue.Enqueue(@($nr, $nc))
            }
        }
    }
}

"=== Level $Level : '*' = reachable from P, 'X' = empty but NOT reachable ==="
for ($r = 0; $r -lt $rc; $r++) {
    $line = ""
    for ($c = 0; $c -lt $cc; $c++) {
        $ch = $rows[$r][$c]
        if ($ch -eq '#') { $line += "#" }
        elseif ($ch -eq 'P') { $line += "P" }
        elseif ($ch -eq 'K') { $line += "K" }
        elseif ($ch -eq 'E') { $line += "E" }
        elseif ($visited[$r, $c]) { $line += "*" }
        else { $line += "X" }
    }
    $line
}