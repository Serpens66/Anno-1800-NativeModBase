# Both computers. setup | restore: second computer only, the host uses lab.ps1. run <n> [H|C|HC]: tools\cmd\<n>.lua, waits for its end. log: host.log of both
param([Parameter(Mandatory)][ValidateSet('setup','restore','run','log')][string]$do,[string]$n,[string]$on='HC',[double]$wait=25)
$ErrorActionPreference='Stop'; . "$PSScriptRoot\config.ps1"; $k="$o\backup-client"
$h=$cfg.documents; $c=$cfg.clientDocuments; $cb=$cfg.clientBin; $hb=$cfg.bin; if(!$c -or !$cb){throw 'client fehlt in local.json'}
$mod=(Get-ChildItem "$draft\mod" -Directory -EA Ignore | select -First 1).Name
function Sums($d){ Get-ChildItem -LiteralPath $d -Recurse -File | ?{$_.Name -notin 'host.log','result.txt','cmd.txt'} | %{ $_.FullName.Substring($d.Length)+'|'+(Get-FileHash -LiteralPath $_.FullName).Hash } }
$dir=@{H="$h\mods\$mod";C="$c\mods\$mod"}
if($do -eq 'run'){
  $lua="$draft\tools\cmd\$n.lua","$o\cmd\$n.lua" | ?{Test-Path $_} | select -First 1; if(!$lua){throw "kein $n.lua"}
  $at=@{}; $new=@{}; $x="$n-$(Get-Date -Format HHmmssff).lua"; $who=$on.ToCharArray()|%{"$_"}
  foreach($s in $who){ $at[$s]=@(Get-Content "$($dir[$s])\result.txt" -EA Ignore).Count; Copy-Item $lua "$($dir[$s])\$x" }
  foreach($s in $who){ [IO.File]::WriteAllText("$($dir[$s])\cmd.txt",$x) }
  $end=(Get-Date).AddSeconds($wait)
  do{ Start-Sleep -Milliseconds 400; foreach($s in $who){ $new[$s]=@(Get-Content "$($dir[$s])\result.txt" -Encoding utf8 -EA Ignore | select -Skip $at[$s]) } }until((Get-Date) -gt $end -or !@($who|?{!($new[$_] -match "<< $n-")}))
  foreach($s in $who){ $new[$s] | %{"$s $_"} | Add-Content "$o\result-all.txt" -Encoding utf8; $new[$s] | ?{$_ -notmatch "`tD |^\S+ D "} | %{"$s "+$_.Substring(0,[Math]::Min(500,$_.Length))} }
  if($who.Count -eq 2){ $f=@($who|%{,@($new[$_] | ?{$_ -match ' (CMP|DUMP|D) '} | %{$_.Substring(9)})}); if($f[0].Count -or $f[1].Count){ $diff=@(Compare-Object @($f[0]) @($f[1])); "VERGLEICH: $($f[0].Count) / $($f[1].Count) Zeilen, $($diff.Count) verschieden"; $diff|select -First 12|%{"$($_.SideIndicator) $($_.InputObject)"} } }
  return }
if($do -eq 'log'){ foreach($p in "$hb\NativeModBase\host.log","$cb\NativeModBase\host.log"){ "--- $p"; Get-Content $p | ?{$_ -match 'takeover|match|ERROR|shared_faults|NativeModBase \d|TakeoverMod|unavailable'} | select -Last 25 | %{$_.Substring(0,[Math]::Min(260,$_.Length))} }; return }
if((& "$drafts\AnnoLos\Send.ps1" status -Channel $cfg.clientChannel).state -ne 'idle'){throw 'Zweiter Rechner nicht idle'}
if($do -eq 'setup'){
  if(!(Test-Path "$h\mods-$(Split-Path -Leaf $draft)-hold")){throw 'erst lab.ps1 setup'}
  if(@(Get-ChildItem -LiteralPath "$c\mods" -Force).Count){throw 'Zweiter Rechner: mods nicht leer'}
  foreach($x in 'version.dll','scripts','NativeModBase'){ if(Test-Path "$cb\$x"){ throw "Zweiter Rechner vorhanden: $x" } }
  if(Test-Path $k){throw 'Backup existiert'}; New-Item -ItemType Directory $k | Out-Null
  foreach($x in 'accounts','config'){ robocopy "$c\$x" "$k\$x" /E /COPY:DAT /DCOPY:T /MT:8 /NFL /NDL /NJH /NJS /NP | Out-Null; if($LASTEXITCODE -ge 8){throw 'Backup des zweiten Rechners'} }
  Get-ChildItem -LiteralPath "$c\accounts" -Recurse -File | %{ [pscustomobject]@{Path=$_.FullName;Hash=(Get-FileHash -LiteralPath $_.FullName).Hash} } | Export-Csv "$k\accounts.csv"
  (Get-Item "$c\mods").LastWriteTimeUtc.ToString('o') | Set-Content "$k\modsdir.txt"; (Get-ChildItem $cb).Name | Set-Content "$k\bin.txt"; (Get-ChildItem $c).Name | Set-Content "$k\docs.txt"
  Copy-Item "$h\mods\*" "$c\mods" -Recurse; foreach($x in 'version.dll','scripts','NativeModBase'){ if(Test-Path "$hb\$x"){Copy-Item "$hb\$x" $cb -Recurse} }
  foreach($p in ,("$h\mods","$c\mods")+,("$hb\scripts","$cb\scripts")+,("$hb\NativeModBase","$cb\NativeModBase")){ if(Test-Path $p[0]){"$(Split-Path -Leaf $p[0]) diff $(@(Compare-Object @(Sums $p[0]) @(Sums $p[1])).Count)"} }; return }
if(!(Test-Path "$k\modsdir.txt")){throw 'kein setup dieses Entwurfs aktiv'}
New-Item -ItemType Directory "$o\crash-client" -Force | Out-Null; Copy-Item "$cb\scripts\crash*.txt","$cb\scripts\crash*.dmp","$cb\scripts\race*","$cb\NativeModBase\host.log" "$o\crash-client" -EA Ignore
if($mod -and (Test-Path $dir.C)){Remove-Item -LiteralPath $dir.C -Recurse}
foreach($x in 'version.dll','scripts','NativeModBase'){ if(Test-Path "$cb\$x"){Remove-Item -LiteralPath "$cb\$x" -Recurse} }
(Get-Item "$c\mods").LastWriteTimeUtc=[datetime]::Parse((Get-Content "$k\modsdir.txt"),$null,'RoundtripKind')
"mods uebrig $(@(Get-ChildItem "$c\mods" -Force).Count) bin diff $(@(Compare-Object (Get-Content "$k\bin.txt") (Get-ChildItem $cb).Name).Count) docs diff $(@(Compare-Object (Get-Content "$k\docs.txt") (Get-ChildItem $c).Name).Count)"
$old=Import-Csv "$k\accounts.csv"
'geaendert/fehlt:'; $old | ?{ !(Test-Path -LiteralPath $_.Path) -or (Get-FileHash -LiteralPath $_.Path).Hash -ne $_.Hash } | % Path
'neu:'; Get-ChildItem -LiteralPath "$c\accounts" -Recurse -File | ?{$_.FullName -notin $old.Path} | % FullName
Get-ChildItem "$k\config" -Recurse -File | %{ $p=$_.FullName.Replace("$k\config","$c\config"); if((Get-FileHash $p).Hash -ne (Get-FileHash $_.FullName).Hash){"config anders: $p"} }
