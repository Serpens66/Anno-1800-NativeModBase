param([Parameter(Mandatory)][ValidateSet('setup','log','restore')][string]$do,[string[]]$saves)   # setup -saves: copies of own saves for the test profile UiExtLab
$ErrorActionPreference='Stop'; . "$PSScriptRoot\..\..\_shared\config.ps1"; $d=$cfg.documents   # start it in out\live
$b=$cfg.bin; $k="$o\backup"; $h="$d\mods-UiExtensions-hold"; $acc=$cfg.account
function Files($p){Get-ChildItem $p -Recurse -File | %{"$($_.FullName)|$($_.Length)|$($_.LastWriteTimeUtc.Ticks)"}}
if($do -ne 'log' -and (Get-Process Anno1800,Anno1800_plus -EA Ignore)){throw 'Anno laeuft'}
switch($do){
'setup' {
  foreach($x in 'version.dll','version.ini','scripts','NativeModBase'){if(Test-Path "$b\$x"){throw "vorhanden: $x"}}
  if(Get-ChildItem $d -Directory | ?{$_.Name -like 'mods-*-hold' -or $_.Name -like 'mods.*'}){throw 'anderer Test aktiv'}
  if(Test-Path $k){throw 'Backup existiert schon'}; if(!(Test-Path "$acc\accountdata.a7s")){throw 'account in local.json pruefen'}; if(Test-Path "$acc\UiExtLab"){throw 'Testprofil existiert'}
  New-Item -ItemType Directory $k | Out-Null
  robocopy "$d\accounts" "$k\accounts" /E /COPY:DAT /DCOPY:T /MT:8 /NFL /NDL /NJH /NJS /NP | Out-Null; if($LASTEXITCODE -ge 8){throw 'Backup'}
  robocopy "$d\config" "$k\config" /E /COPY:DAT /DCOPY:T /NFL /NDL /NJH /NJS /NP | Out-Null; if($LASTEXITCODE -ge 8){throw 'Backup'}
  Files "$d\accounts" | Set-Content "$k\accounts.txt"
  Get-ChildItem "$d\mods" -Force | %{"$($_.Name)|$($_.LastWriteTimeUtc.Ticks)"} | Set-Content "$k\mods.txt"
  (Get-Item "$d\mods").LastWriteTimeUtc.Ticks | Set-Content "$k\modsdir.txt"
  Get-ChildItem $b -Name | Set-Content "$k\bin.txt"; Get-ChildItem $d -Name | Set-Content "$k\docs.txt"
  New-Item -ItemType Directory $h | Out-Null
  Get-ChildItem -LiteralPath "$d\mods" -Force | %{Move-Item -LiteralPath $_.FullName -Destination $h}
  Copy-Item "$o\mods\*" "$d\mods" -Recurse
  New-Item -ItemType Directory "$acc\UiExtLab" | Out-Null
  if($saves){Copy-Item -LiteralPath $saves "$acc\UiExtLab"}
  New-Item -ItemType Directory "$b\scripts","$b\NativeModBase\modules" | Out-Null
  Copy-Item $cfg.loader $b; Copy-Item "$o\NativeModBase.asi" "$b\scripts"
  Set-Content "$b\NativeModBase\NativeModBase.ini" "[Mods]`r`nApproveAll=1"
  $e=[IO.File]::ReadAllText("$d\config\engine.ini"); $n=$e -replace '("MasterVolume"\s*:\s*)[\d.]+','${1}0'; if($n -eq $e -and $e -notmatch '"MasterVolume"\s*:\s*0,'){throw 'Ton'}
  [IO.File]::WriteAllText("$d\config\engine.ini",$n)
  "hold $((Get-ChildItem $h -Force).Count), mods $((Get-ChildItem "$d\mods" -Name) -join ',')"
}
'log' { Get-Content "$b\NativeModBase\host.log" | ?{$_ -match 'pid=|mod modules|native module|uiext|ui_|conditions|value|ship|reject|ERROR|fault|activation'} | %{$_.Substring(0,[Math]::Min(230,$_.Length))} }
'restore' {
  Get-ChildItem "$o\mods" -Name | %{if(Test-Path -LiteralPath "$d\mods\$_"){Remove-Item -LiteralPath "$d\mods\$_" -Recurse}}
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
