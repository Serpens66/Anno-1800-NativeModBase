param([string]$Source="$PSScriptRoot/../AnnoTestWatcher/Watch.ps1")
$ErrorActionPreference='Stop'
$box=Join-Path "$PSScriptRoot/../out" ('probe-'+[guid]::NewGuid().ToString('N'))
[void][IO.Directory]::CreateDirectory($box)
$watcher='test'
$state='idle';$seq=49;$reply='ok';$settingsBackup="$box\absent"
function Write-WatcherEvent([string]$message){Write-Host $message}
function NowSeconds { [DateTimeOffset]::UtcNow.ToUnixTimeSeconds() }
function Get-ConnectPresence {return $false}
$sourceText=[IO.File]::ReadAllText((Resolve-Path $Source).Path)
$begin=$sourceText.IndexOf('function Publish {')
. ([scriptblock]::Create($sourceText.Substring($begin,$sourceText.IndexOf('function Get-TestWindow')-$begin)))
Add-Type -TypeDefinition 'using System;using System.IO;using System.Threading;public class HoldReader{public static void Read(string file){var f=File.Open(file,FileMode.Open,FileAccess.Read,FileShare.Read);new Thread(delegate(){Thread.Sleep(240);f.Dispose();}).Start();}}'
Publish
[HoldReader]::Read("$box\status.json")
try{Publish;'published'}catch{$_.Exception.GetBaseException().Message;Start-Sleep -Milliseconds 350;$state='offline';Publish}
Get-Content "$box\status.json"
foreach($f in 'status.json','test.tmp','test.bak','watcher.log'){if([IO.File]::Exists("$box\$f")){[IO.File]::Delete("$box\$f")}}
[IO.Directory]::Delete($box,$false)
