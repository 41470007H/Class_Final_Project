# Definitive reachability diagnostic. ASCII-only.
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

Write-Output "Level $Level : rows=$rc cols=$cc"
Write-Output "Row lengths:"
for ($r = 0; $r -lt $rc; $r++) { Write-Output ("  row {0,2}: len={1}  '{2}'" -f $r, $rows[$r].Length, $rows[$r]) }

# locate P, K, E
$pR=-1;$pC=-1;$kR=-1;$kC=-1;$eR=-1;$eC=-1
for ($r=0;$r -lt $rc;$r++){
  for ($c=0;$c -lt $rows[$r].Length;$c++){
    $ch=$rows[$r][$c]
    if ($ch -eq 'P'){$pR=$r;$pC=$c}
    elseif ($ch -eq 'K'){$kR=$r;$kC=$c}
    elseif ($ch -eq 'E'){$eR=$r;$eC=$c}
  }
}
Write-Output "P=($pR,$pC) K=($kR,$kC) E=($eR,$eC)"

# flood fill from P with BFS distance + parent for path
$dist = New-Object 'int[,]' $rc,$cc
$par  = New-Object 'int[,]' $rc,$cc
for($i=0;$i -lt $rc;$i++){for($j=0;$j -lt $cc;$j++){$dist[$i,$j]=-1;$par[$i,$j]=-1}}
$q = New-Object System.Collections.Queue
$dist[$pR,$pC]=0; $q.Enqueue(@($pR,$pC))
$dirs=@(@(-1,0),@(1,0),@(0,-1),@(0,1))
while($q.Count -gt 0){
  $cur=$q.Dequeue(); $r=$cur[0];$c=$cur[1]
  foreach($d in $dirs){
    $nr=$r+$d[0];$nc=$c+$d[1]
    if($nr -ge 0 -and $nr -lt $rc -and $nc -ge 0 -and $nc -lt $cc){
      if($dist[$nr,$nc] -lt 0 -and $rows[$nr][$nc] -ne '#'){
        $dist[$nr,$nc]=$dist[$r,$c]+1
        $par[$nr,$nc]=$r*100+$c
        $q.Enqueue(@($nr,$nc))
      }
    }
  }
}

Write-Output ""
Write-Output "Distance grid (-1 = unreachable):"
for ($r=0;$r -lt $rc;$r++){
  $line=""
  for($c=0;$c -lt $cc;$c++){
    $d=$dist[$r,$c]
    if($rows[$r][$c] -eq '#'){$line+=" #"}
    elseif($d -lt 0){$line+=" X"}
    else{$line+=(" {0:d2}" -f $d)}
  }
  Write-Output ("row {0,2}: {1}" -f $r,$line)
}

Write-Output ""
if ($dist[$kR,$kC] -lt 0) {
  Write-Output "RESULT: K NOT REACHABLE from P"
} else {
  Write-Output "RESULT: K reachable, distance=$($dist[$kR,$kC])"
  # reconstruct path
  $path=@()
  $cur=$kR*100+$kC
  while($cur -ge 0){
    $r=[math]::Floor($cur/100);$c=$cur%100
    $path += ,@($r,$c)
    if($r -eq $pR -and $c -eq $pC){break}
    $cur=$par[$r,$c]
  }
  [array]::Reverse($path)
  Write-Output ("Path length: {0}" -f $path.Count)
  Write-Output ("Path: " + (($path | ForEach-Object { "({0},{1})" -f $_[0],$_[1] }) -join " -> "))
}
