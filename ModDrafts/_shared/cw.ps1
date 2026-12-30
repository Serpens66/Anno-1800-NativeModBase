# Second computer: close the game, switch to the window profile, start again
$ErrorActionPreference='Stop'; . "$PSScriptRoot\config.ps1"; $s="$drafts\AnnoLos\Send.ps1"; $ch=$cfg.clientChannel
function Idle{ for($i=0;$i -lt 40;$i++){ $r=& $s status -Channel $ch; if($r.state -eq 'idle'){return $true}; Start-Sleep 1 }; $false }
if((& $s status -Channel $ch).state -ne 'idle'){ & $s close -Channel $ch | Out-Null }
if(!(Idle)){ "nicht idle: $((& $s status -Channel $ch).state)"; return }
& $s windowed -Channel $ch | select state,reply,restorePending | ConvertTo-Json -Compress
& $s start -Channel $ch | select state,reply | ConvertTo-Json -Compress
