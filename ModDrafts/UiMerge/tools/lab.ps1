param([Parameter(Mandatory)][ValidateSet('setup','client','compare','log','restore','restoreclient')][string]$do,[string[]]$mods)   # setup -mods 'aa UI Test Copy',... ; without profile, enough for the main menu
$ErrorActionPreference='Stop'; . "$PSScriptRoot\..\..\_shared\config.ps1"; $d=$cfg.documents   # start it in out\live
$b=$cfg.bin; $k="$o\backup"; $h="$d\mods-UiMerge-hold"
$cd=$cfg.clientDocuments; $cb=$cfg.clientBin; $send="$drafts\AnnoLos\Send.ps1"; $ch=$cfg.clientChannel
function Sums($p){Get-ChildItem -LiteralPath $p -Recurse -File | %{$_.FullName.Substring($p.Length)+'|'+(Get-FileHash -LiteralPath $_.FullName).Hash}}
function Files($p){Get-ChildItem $p -Recurse -File | %{"$($_.FullName)|$($_.Length)|$($_.LastWriteTimeUtc.Ticks)"}}
if($do -notin 'log','compare','restoreclient' -and (Get-Process Anno1800,Anno1800_plus -EA Ignore)){throw 'Anno laeuft'}
switch($do){
'setup' {
  foreach($x in 'version.dll','version.ini','scripts','NativeModBase'){if(Test-Path "$b\$x"){throw "vorhanden: $x"}}
  if(Get-ChildItem $d -Directory | ?{$_.Name -like 'mods-*-hold' -or $_.Name -like 'mods.*'}){throw 'anderer Test aktiv'}
  if(Test-Path $k){throw 'Backup existiert schon'}
  New-Item -ItemType Directory $k | Out-Null
  robocopy "$d\accounts" "$k\accounts" /E /COPY:DAT /DCOPY:T /MT:8 /NFL /NDL /NJH /NJS /NP | Out-Null; if($LASTEXITCODE -ge 8){throw 'Backup'}
  robocopy "$d\config" "$k\config" /E /COPY:DAT /DCOPY:T /NFL /NDL /NJH /NJS /NP | Out-Null; if($LASTEXITCODE -ge 8){throw 'Backup'}
  Files "$d\accounts" | Set-Content "$k\accounts.txt"
  Get-ChildItem "$d\mods" -Force | %{"$($_.Name)|$($_.LastWriteTimeUtc.Ticks)"} | Set-Content "$k\mods.txt"
  (Get-Item "$d\mods").LastWriteTimeUtc.Ticks | Set-Content "$k\modsdir.txt"
  Get-ChildItem $b -Name | Set-Content "$k\bin.txt"; Get-ChildItem $d -Name | Set-Content "$k\docs.txt"
  New-Item -ItemType Directory $h | Out-Null
  Get-ChildItem -LiteralPath "$d\mods" -Force | %{Move-Item -LiteralPath $_.FullName -Destination $h}
  foreach($m in $mods){Copy-Item "$draft\out\gametest\$m" "$d\mods" -Recurse}
  Copy-Item "$drafts\ScrollableBuildTabs\Scrollable Construction Tabs (Serp)" "$d\mods\Scrollable Construction Tabs" -Recurse
  Copy-Item "$draft\out\mod\zz UI Merge" "$d\mods" -Recurse
  New-Item -ItemType Directory "$b\scripts","$b\NativeModBase\modules" | Out-Null
  Copy-Item $cfg.loader $b; Copy-Item "$drafts\SessionBuildMenu\out\release\NativeModBase.asi" "$b\scripts"
  Set-Content "$b\NativeModBase\NativeModBase.ini" "[Mods]`r`nApproveAll=1"
  $e=[IO.File]::ReadAllText("$d\config\engine.ini"); $n=$e -replace '("MasterVolume"\s*:\s*)[\d.]+','${1}0'; if($n -eq $e -and $e -notmatch '"MasterVolume"\s*:\s*0,'){throw 'Ton'}
  [IO.File]::WriteAllText("$d\config\engine.ini",$n)
  "hold $((Get-ChildItem $h -Force).Count), mods $((Get-ChildItem "$d\mods" -Name) -join ',')"
}
# Second computer: same mods and modules, its watcher must be idle
'client' {
  if((& $send status -Channel $ch).state -ne 'idle'){throw 'Zweiter Rechner nicht idle'}
  if(@(Get-ChildItem -LiteralPath "$cd\mods" -Force).Count){throw 'Zweiter Rechner: mods nicht leer'}
  foreach($x in 'version.dll','scripts','NativeModBase'){if(Test-Path "$cb\$x"){throw "Zweiter Rechner vorhanden: $x"}}
  foreach($x in 'accounts','config'){robocopy "$cd\$x" "$k\client-$x" /E /COPY:DAT /DCOPY:T /NFL /NDL /NJH /NJS /NP | Out-Null; if($LASTEXITCODE -ge 8){throw 'Backup des zweiten Rechners'}}
  Sums "$cd\accounts" | Set-Content "$k\client-accounts.txt"; Sums "$cd\config" | Set-Content "$k\client-config.txt"
  Get-ChildItem $cb -Name | Set-Content "$k\client-bin.txt"; (Get-Item "$cd\mods").LastWriteTimeUtc.Ticks | Set-Content "$k\client-modsdir.txt"
  Get-ChildItem "$d\mods" | %{Copy-Item $_.FullName "$cd\mods" -Recurse}
  Copy-Item "$b\version.dll" $cb; Copy-Item "$b\scripts","$b\NativeModBase" $cb -Recurse
}
'compare' { "mods diff $(@(Compare-Object (Sums "$d\mods") (Sums "$cd\mods")).Count), Dateien $(@(Sums "$d\mods").Count)"; Get-ChildItem "$cd\mods\zz UI Merge\data" -Recurse -File -EA Ignore | %{"$($_.Name) $($_.Length)"}
  Get-Content "$cb\NativeModBase\host.log" | ?{$_ -match 'pid=|serp.uimerge:|reject|ERROR|fault'} | select -Last 12 | %{$_.Substring(0,[Math]::Min(230,$_.Length))} }
'restoreclient' {
  if((& $send status -Channel $ch).state -ne 'idle'){throw 'Zweiter Rechner nicht idle'}
  foreach($x in Get-ChildItem "$d\mods" -Name){if(Test-Path -LiteralPath "$cd\mods\$x"){Remove-Item -LiteralPath "$cd\mods\$x" -Recurse}}
  Remove-Item "$cb\version.dll"; Remove-Item "$cb\scripts","$cb\NativeModBase" -Recurse
  (Get-Item "$cd\mods").LastWriteTimeUtc=[datetime]::new([long](Get-Content "$k\client-modsdir.txt"),'Utc')
  "Zweiter Rechner: mods uebrig $(@(Get-ChildItem "$cd\mods" -Force).Count), bin diff $(@(Compare-Object (Get-Content "$k\client-bin.txt") (Get-ChildItem $cb -Name)).Count)"
  'config:'; Compare-Object (Get-Content "$k\client-config.txt") @(Sums "$cd\config") | ft -auto | Out-String -Width 200; 'Konto:'; Compare-Object (Get-Content "$k\client-accounts.txt") @(Sums "$cd\accounts") | ft -auto | Out-String -Width 200
}
'log' { Get-Content "$b\NativeModBase\host.log" | ?{$_ -match 'pid=|mod modules|native module|uimerge|ui merge|reject|ERROR|fault|activation'} | %{$_.Substring(0,[Math]::Min(230,$_.Length))} }
'restore' {
  foreach($x in (Get-ChildItem "$draft\out\gametest" -Directory -Name)+'zz UI Merge','Scrollable Construction Tabs'){if(Test-Path -LiteralPath "$d\mods\$x"){Remove-Item -LiteralPath "$d\mods\$x" -Recurse}}
  if(Get-ChildItem "$d\mods" -Force){throw "Fremdes in mods: $((Get-ChildItem "$d\mods" -Force -Name) -join ',')"}
  Get-ChildItem -LiteralPath $h -Force | %{Move-Item -LiteralPath $_.FullName -Destination "$d\mods"}
  if(!(Get-ChildItem -LiteralPath $h -Force)){Remove-Item -LiteralPath $h}
  Remove-Item "$b\version.dll"; Remove-Item "$b\scripts","$b\NativeModBase" -Recurse
  Copy-Item "$k\config\*" "$d\config" -Recurse -Force
  (Get-Item "$d\mods").LastWriteTimeUtc=[datetime]::new([long](Get-Content "$k\modsdir.txt"),'Utc')
  "bin diff $(@(Compare-Object (Get-Content "$k\bin.txt") (Get-ChildItem $b -Name)).Count); docs diff $(@(Compare-Object (Get-Content "$k\docs.txt") (Get-ChildItem $d -Name)).Count)"
  "mods diff $(@(Compare-Object (Get-Content "$k\mods.txt") (Get-ChildItem "$d\mods" -Force | %{"$($_.Name)|$($_.LastWriteTimeUtc.Ticks)"})).Count)"
  'Konto:'; Compare-Object (Get-Content "$k\accounts.txt") (Files "$d\accounts") | ft -auto | Out-String -Width 220
}}
