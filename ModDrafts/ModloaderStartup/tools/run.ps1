# run.ps1 -n COUNT: starts the unmodified game on the hidden test desktop, samples it and ends it.
# Stops at the first start that has no completed pass after -max seconds and leaves that game running.
param([int]$n=1,[int]$max=32,[string]$log='runs.jsonl',[int]$force=0,[switch]$go)
$ErrorActionPreference='Stop'; $t=$PSScriptRoot; $o=(New-Item -ItemType Directory -Force "$t\..\out").FullName; Set-Location $o; . "$t\..\..\_shared\config.ps1"
$ch="$drafts\AnnoLos\AnnoTestWatcher\channel"; $send="$drafts\AnnoLos\Send.ps1"
$py=$cfg.python
for($i=1;$i -le $n;$i++){
  if(Get-Process Anno1800,Anno1800_plus -EA Ignore){throw 'Anno laeuft'}
  $s=Get-Content "$ch\status.json" -Raw|ConvertFrom-Json; if($s.state -ne 'idle'){& $send abandon -Channel $ch|Out-Null}
  $at=Get-Date -Format o; & $send start -Channel $ch|Out-Null
  if($force){$f=Start-Process $py -ArgumentList "`"$t\force.py`" $max $force" -NoNewWindow -PassThru -RedirectStandardOutput "$o\force.txt"}
  $j=& $py "$t\probe.py" $max; $r=$j|ConvertFrom-Json
  Add-Content "$o\$log" ('{"at":"'+$at+'",'+$j.Substring(1))
  if(!$r.rows){"kein Spielprozess"; return}
  $l=$r.rows[-1]; "$i ok=$($r.ok) t=$($l[0]) state=$($l[1].state) loader=$($l[1].loader) modio=$($l[1].modio) sdk=$($l[1].sdk) jobs=$($l[1].jobs) hist=$(($r.hist|select -Last 2) -join ' | ')"
  if($force){$f.WaitForExit(); "   "+(Get-Content "$o\force.txt")}
  if(!$r.ok -and !$go){"FEHLERFALL, Spiel laeuft weiter"; return}
  $e=& $send instances -Channel $ch; foreach($x in $e.instances){& $send terminate -Channel $ch -Instance $x.instance|Out-Null}
  for($q=0;$q -lt 40 -and (Get-Process Anno1800 -EA Ignore);$q++){Start-Sleep -Milliseconds 250}; Start-Sleep 7
}
