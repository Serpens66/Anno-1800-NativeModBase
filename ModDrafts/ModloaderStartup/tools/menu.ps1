# one forced start with the fix, left running until the menu is reached
$t=$PSScriptRoot; $o=(New-Item -ItemType Directory -Force "$t\..\out").FullName; Set-Location $o; . "$t\..\..\_shared\config.ps1"; $ch="$drafts\AnnoLos\AnnoTestWatcher\channel"; $send="$drafts\AnnoLos\Send.ps1"; $py=$cfg.python
$s=Get-Content "$ch\status.json" -Raw|ConvertFrom-Json; if($s.state -ne 'idle'){& $send abandon -Channel $ch|Out-Null}
& $send start -Channel $ch|Out-Null; & $py "$t\force.py" 30 700; Start-Sleep 22; & $py "$t\probe.py" 1
$l=Get-ChildItem "$($cfg.documents)\log\Anno1800_LOGFILE*"|sort LastWriteTime|select -Last 1
Get-Content $l.FullName|?{$_ -match 'FinalizeLoad|Startup Complete|RenderEngine Finished'}|%{$_.Substring(0,[Math]::Min(140,$_.Length))}
$e=& $send instances -Channel $ch; foreach($x in $e.instances){& $send terminate -Channel $ch -Instance $x.instance|Out-Null}
