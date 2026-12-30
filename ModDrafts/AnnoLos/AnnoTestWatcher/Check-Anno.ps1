$ErrorActionPreference='Stop'
$root=if($args.Count){[IO.Path]::GetFullPath($args[0])}else{Split-Path -Parent $PSScriptRoot}
$channel=Join-Path $PSScriptRoot 'channel'
$doc=Join-Path ([Environment]::GetFolderPath('MyDocuments')) 'Anno 1800'
$config=Join-Path $doc 'config\engine.ini'
$state=Get-Content -LiteralPath "$channel\status.json" -Raw|ConvertFrom-Json
$exe=Join-Path $root 'Bin\Win64\Anno1800.exe'
$proc=@(Get-Process Anno1800 -ErrorAction SilentlyContinue|Where-Object {$_.Path -eq $exe})
if($proc.Count -ne 1 -or $state.state -ne 'window'){throw 'Expected one active Anno watcher game'}
$p=$proc[0]
$data=[ordered]@{run=$state.runId;pid=$p.Id;ageSec=[int]((Get-Date)-$p.StartTime).TotalSeconds;cpuSec=$p.CPU;memoryMB=[int]($p.WorkingSet64/1MB)}
if(Test-Path -LiteralPath $config){
    $text=Get-Content -LiteralPath $config -Raw
    if($text -match '"DeviceType"\s*:\s*"(DX11|DX12)"'){$data['graphics']=$Matches[1]}
    if($text -match '"DisableInputWhenClientIsNotFocused"\s*:\s*(true|false)'){$data['ignoreUnfocused']=$Matches[1]}
    $data['connectProcess']=[bool](Get-Process upc,UbisoftConnect -ErrorAction SilentlyContinue)
    foreach($key in 'FullscreenType','ScreenXSize','ScreenYSize','NoWindowFrame'){
        if($text -match ('"'+$key+'"\s*:\s*([0-9]+|true|false)')){$data[$key]=$Matches[1]}
    }
}
$log=Get-ChildItem -LiteralPath "$doc\log" -Filter 'Anno1800*.log' -File -ErrorAction SilentlyContinue|Where-Object {$_.LastWriteTime -ge $p.StartTime.AddSeconds(-5)}|Sort-Object LastWriteTime -Descending|Select-Object -First 1
if($log){
    $data['logBytes']=$log.Length
    $data['logAgeSec']=[int]((Get-Date)-$log.LastWriteTime).TotalSeconds
    foreach($key in 'mainmenue','desync','FATAL','ERROR','BinkMovie','DX11','DX12','D3D','device removed','present failed','minimized'){
        $data[$key]=@(Select-String -LiteralPath $log.FullName -SimpleMatch $key).Count
    }
}
$data['userModFolders']=@(Get-ChildItem -LiteralPath "$doc\mods" -Directory -ErrorAction SilentlyContinue).Count
if($log){
  $data['errorGroups']=@(Select-String -LiteralPath $log.FullName -Pattern '\bERROR\]'|ForEach-Object {if($_.Line -match '\bERROR\]\s*([a-zA-Z0-9_:]+)'){$Matches[1]}}|Group-Object|ForEach-Object {"$($_.Name) $($_.Count)"})
}
if($log){
  $data['natUndetermined']=@(Select-String -LiteralPath $log.FullName -SimpleMatch 'Could not determine NAT Type').Count
  $data['matchmakingErrors']=@(Select-String -LiteralPath $log.FullName -SimpleMatch 'Error occurred in Matchmaking').Count
}
$data|ConvertTo-Json|Set-Content -LiteralPath "$channel\game-check.json" -Encoding ASCII
$data

