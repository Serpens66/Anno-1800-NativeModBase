# Several steps on the host: s.ps1 "click 204 429 4" "drag 10 10 90 10 2" "wheel 500 300 -3 2" "snap name". The number at the end is the wait
$ErrorActionPreference='Stop'
foreach($c in $args){ $p=$c -split ' '; if($p[0] -eq 'snap'){Copy-Item 'H.jpg' "$($p[1]).jpg"; continue}
  if($p[0] -eq 'drag'){ & "$PSScriptRoot\uc.ps1" -a drag -x ([int]$p[1]) -y ([int]$p[2]) -x2 ([int]$p[3]) -y2 ([int]$p[4]) -wait ([int]$p[5]) | Out-Null; continue }
  if($p[0] -eq 'wheel'){ & "$PSScriptRoot\uc.ps1" -a wheel -x ([int]$p[1]) -y ([int]$p[2]) -x2 ([int]$p[3]) -wait ([int]$p[4]) | Out-Null; continue }
  & "$PSScriptRoot\uc.ps1" -a $p[0] -x ([int]$p[1]) -y ([int]$p[2]) -wait ([int]$p[3]) | Out-Null }
