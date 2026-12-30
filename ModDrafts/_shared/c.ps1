# Second computer through its watcher: c.ps1 capture|click|escape|stop|... [x y]. Coordinates belong to the whole window
param([string]$a='capture',[int]$x=-1,[int]$y=-1,[int]$wait=2,[string]$n='C')
$ErrorActionPreference='Stop'; . "$PSScriptRoot\config.ps1"; $s="$drafts\AnnoLos\Send.ps1"; $ch=$cfg.clientChannel
if($a -eq 'click' -and (Test-Path "$ch\window.bmp")){ $z=[IO.File]::ReadAllBytes("$ch\window.bmp"); if([BitConverter]::ToInt32($z,18) -eq 1052){$x=[int]($x/1.5);$y=[int]($y/1.5)} }   # unscaled window
if($a -eq 'click'){& $s click -Channel $ch -X $x -Y $y|Out-Null}elseif($a -ne 'capture'){& $s $a -Channel $ch|select state,reply|ConvertTo-Json -Compress}
Start-Sleep $wait
if($a -in 'capture','click','escape','stop'){ & $s capture -Channel $ch | select state,testPid,reply | ConvertTo-Json -Compress
 Add-Type -AssemblyName System.Drawing; $ms=[IO.MemoryStream]::new([IO.File]::ReadAllBytes("$ch\window.bmp")); $b=[Drawing.Image]::FromStream($ms); "$($b.Width)x$($b.Height)"; $b.Save("$o\$n.jpg",[Drawing.Imaging.ImageFormat]::Jpeg); $b.Dispose() }
