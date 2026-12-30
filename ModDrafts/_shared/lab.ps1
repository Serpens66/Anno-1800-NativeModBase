# Host: setup | restore | run. Uses ..\mod, bin\ and *.asi of the draft, works for every draft with this layout
param([Parameter(Mandatory)][ValidateSet('setup','restore','run')][string]$do,[string]$n,[double]$wait=3)
$ErrorActionPreference='Stop'; . "$PSScriptRoot\config.ps1"; $d=$cfg.documents
$mods=@(Get-ChildItem "$draft\mod" -Directory -EA Ignore); $m=if($mods){"$d\mods\$($mods[0].Name)"}
$b=$cfg.bin; $k="$o\backup"; $h="$d\mods-$(Split-Path -Leaf $draft)-hold"
function Files($p){Get-ChildItem $p -Recurse -File | %{"$($_.FullName)|$($_.Length)|$($_.LastWriteTimeUtc.Ticks)"}}
if($do -eq 'run'){   # tools\cmd\<n>.lua, or a quick one from out\cmd, in the running game, prints the new lines
  $at=@(Get-Content "$m\result.txt" -EA Ignore).Count
  if($n){ $lua="$draft\tools\cmd\$n.lua","$o\cmd\$n.lua" | ?{Test-Path $_} | select -First 1; if(!$lua){throw "kein $n.lua"}
    $x="$n-$(Get-Date -Format HHmmssff).lua"; Copy-Item $lua "$m\$x"; [IO.File]::WriteAllText("$m\cmd.txt",$x) }
  $end=(Get-Date).AddSeconds($wait); do{ Start-Sleep -Milliseconds 300; $new=@(Get-Content "$m\result.txt" -Encoding utf8 -EA Ignore | select -Skip $at) }until((Get-Date) -gt $end -or ($n -and $new -match "<< $n-"))
  $new | %{$_.Substring(0,[Math]::Min(700,$_.Length))} | Tee-Object -Append "$o\result-all.txt"; return }
if(Get-Process Anno1800,Anno1800_plus -EA Ignore){throw 'Anno laeuft'}
if($do -eq 'setup'){
  # serp_luaext.lua is not part of the repository, see the README of the draft
  foreach($x in $mods){if((Test-Path "$($x.FullName)\lib.lua") -and !(Test-Path "$($x.FullName)\serp_luaext.lua")){throw "serp_luaext.lua fehlt in $($x.Name)"}}
  $asi=@(Get-ChildItem "$o\*.asi"); $nmb=Test-Path "$o\bin\NativeModBase.asi"
  if(($asi -or $nmb) -and !(Test-Path $cfg.loader)){throw 'ASILoader fehlt'}
  foreach($x in 'version.dll','version.ini','scripts','NativeModBase'){if(Test-Path "$b\$x"){throw "vorhanden: $x"}}
  if(Get-ChildItem $d -Directory | ?{$_.Name -like 'mods-*-hold' -or $_.Name -like 'mods.*'}){throw 'anderer Test aktiv'}
  if(Test-Path $k){throw 'Backup existiert schon'}
  New-Item -ItemType Directory $k | Out-Null
  robocopy "$d\accounts" "$k\accounts" /E /COPY:DAT /DCOPY:T /MT:8 /NFL /NDL /NJH /NJS /NP | Out-Null; if($LASTEXITCODE -ge 8){throw 'Backup'}
  robocopy "$d\config" "$k\config" /E /COPY:DAT /DCOPY:T /NFL /NDL /NJH /NJS /NP | Out-Null; if($LASTEXITCODE -ge 8){throw 'Backup'}
  Files "$d\accounts" | Set-Content "$k\accounts.txt"
  Get-ChildItem "$d\mods" -Force | %{"$($_.Name)|$($_.LastWriteTimeUtc.Ticks)"} | Set-Content "$k\mods.txt"
  (Get-Item "$d\mods").LastWriteTimeUtc.Ticks | Set-Content "$k\modsdir.txt"; Get-ChildItem $d -Name | Set-Content "$k\docs.txt"
  New-Item -ItemType Directory $h | Out-Null
  Get-ChildItem -LiteralPath "$d\mods" -Force | %{Move-Item -LiteralPath $_.FullName -Destination $h}
  $mods | %{Copy-Item -LiteralPath $_.FullName "$d\mods" -Recurse}
  # Host, module and the audited ASI loader. Nothing of this exists before the test.
  if($asi -or $nmb){ New-Item -ItemType Directory "$b\scripts" | Out-Null; Copy-Item $cfg.loader $b; $asi | Copy-Item -Destination "$b\scripts"; if(Test-Path "$o\race.ini"){Copy-Item "$o\race.ini" "$b\scripts"} }
  if($nmb){ New-Item -ItemType Directory "$b\NativeModBase\modules" | Out-Null; Copy-Item "$o\bin\NativeModBase.asi" "$b\scripts"; Copy-Item "$o\bin\NativeFixes.dll","$o\bin\NativeFixes.ini" "$b\NativeModBase\modules" }
  $e=[IO.File]::ReadAllText("$d\config\engine.ini"); $n=$e -replace '("MasterVolume"\s*:\s*)[\d.]+','${1}0'; if($n -eq $e -and $e -notmatch '"MasterVolume"\s*:\s*0,'){throw 'Ton'}
  [IO.File]::WriteAllText("$d\config\engine.ini",$n)
  "hold $((Get-ChildItem $h -Force).Count), mods $((Get-ChildItem "$d\mods" -Name) -join ',')"; return }
if(!(Test-Path $h) -or !(Test-Path "$k\modsdir.txt")){throw 'kein setup dieses Entwurfs aktiv'}
New-Item -ItemType Directory "$o\crash-host" -Force | Out-Null; Copy-Item "$b\scripts\crash*.txt","$b\scripts\crash*.dmp","$b\scripts\race*","$b\NativeModBase\host.log" "$o\crash-host" -EA Ignore
foreach($x in 'version.dll','scripts','NativeModBase'){ if(Test-Path "$b\$x"){Remove-Item -LiteralPath "$b\$x" -Recurse} }
foreach($x in $mods){ if(Test-Path -LiteralPath "$d\mods\$($x.Name)"){Remove-Item -LiteralPath "$d\mods\$($x.Name)" -Recurse} }
if(Get-ChildItem "$d\mods" -Force){throw "Fremdes in mods: $((Get-ChildItem "$d\mods" -Force -Name) -join ',')"}
Get-ChildItem -LiteralPath $h -Force | %{Move-Item -LiteralPath $_.FullName -Destination "$d\mods"}
if(!(Get-ChildItem -LiteralPath $h -Force)){Remove-Item -LiteralPath $h}
Copy-Item "$k\config\*" "$d\config" -Recurse -Force
(Get-Item "$d\mods").LastWriteTimeUtc=[datetime]::new([long](Get-Content "$k\modsdir.txt"),'Utc')
"docs diff $(@(Compare-Object (Get-Content "$k\docs.txt") (Get-ChildItem $d -Name)).Count)"
"mods diff $(@(Compare-Object (Get-Content "$k\mods.txt") (Get-ChildItem "$d\mods" -Force | %{"$($_.Name)|$($_.LastWriteTimeUtc.Ticks)"})).Count)"
'Konto:'; Compare-Object (Get-Content "$k\accounts.txt") (Files "$d\accounts") | ft -auto | Out-String -Width 220
