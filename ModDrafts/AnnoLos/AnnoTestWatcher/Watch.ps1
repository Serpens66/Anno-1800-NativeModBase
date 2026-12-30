param([string]$GameRoot=(Split-Path -Parent $PSScriptRoot))
$ErrorActionPreference='Stop'
function Write-WatcherEvent([string]$message) {
    try {
        $path=Join-Path $PSScriptRoot 'watcher.log'
        $line='{0:o} pid={1} seq={2} state={3} {4}' -f [DateTimeOffset]::Now,$PID,$seq,$state,($message -replace '[\r\n]+',' ')
        [IO.File]::AppendAllText($path,$line+"`r`n",[Text.UTF8Encoding]::new($false))
    }catch{[Console]::Error.WriteLine("Cannot write watcher.log: $message")}
}
function Write-WatcherWarning([string]$message) {
    Write-WatcherEvent "warning $message"
    Write-Warning $message
}
Write-WatcherEvent 'starting'
try {
$env:PSModulePath=Join-Path $PSHOME 'Modules'
if ($PSScriptRoot.StartsWith('\\') -or $GameRoot.StartsWith('\\')) {throw 'Start locally on the test PC'}
$exe=(Get-Item -LiteralPath (Join-Path $GameRoot 'Bin\Win64\Anno1800.exe')).FullName
$hash=(Get-FileHash -LiteralPath $exe).Hash
if ($hash -ne 'B02B7B98761D6138093010B0E01C327C14F904822A4391D2C32A10E27E709535'){throw 'Unverified game build'}
Add-Type -Path "$PSScriptRoot\Desktop.cs"
Add-Type -Path "$PSScriptRoot\Window.cs"
. "$PSScriptRoot\WindowProfile.ps1"
$box=(New-Item -ItemType Directory -Force "$PSScriptRoot\channel").FullName
$watcher=[guid]::NewGuid().ToString('N')
$mutex=[Threading.Mutex]::new($false,'Local\Anno1800TestWatcher')
try{$locked=$mutex.WaitOne(0)}catch [Threading.AbandonedMutexException]{$locked=$true}
if(!$locked){throw 'Already running'}
$capture=$null
$run='';$desk=[IntPtr]::Zero;$game=$null;$state='idle';$seq=0;$reply='';$last='';$quit=$false
function NowSeconds { [DateTimeOffset]::UtcNow.ToUnixTimeSeconds() }
# Process control is deliberately independent of desktop capture and input.
$instanceList=@()
$listedAt=0
$plusExe=Join-Path (Split-Path -Parent $exe) 'Anno1800_plus.exe'
$plusHash='B37ECD0A61408A4C28A06DD7F88CCF26B515EBFF250323F664B02833012BF94F'
$sessionNumber=[Diagnostics.Process]::GetCurrentProcess().SessionId
function Get-AnnoInstances {
    foreach($candidate in @(Get-Process Anno1800,Anno1800_plus -ErrorAction SilentlyContinue)){
        try {
            if($candidate.SessionId -ne $sessionNumber -or $candidate.Path -notin @($exe,$plusExe)){continue}
            [pscustomobject]@{
                instance=[guid]::NewGuid().ToString('N')
                processId=$candidate.Id
                image=[IO.Path]::GetFileName($candidate.Path)
                startedUtc=$candidate.StartTime.ToUniversalTime().ToString('o')
                isolated=[bool]($game -and !$game.HasExited -and $candidate.Id -eq $game.Id)
            }
        } catch { Write-WatcherWarning "Skipped inaccessible or exited game instance: $($_.Exception.Message)" }
        finally { $candidate.Dispose() }
    }
}
function Stop-AnnoInstance([string]$token) {
    $age=(NowSeconds)-$listedAt
    if($age -lt 0 -or $age -gt 60 -or $token -cnotmatch '^[a-f0-9]{32}$'){throw 'Refresh instances first'}
    $selection=@($instanceList|Where-Object {$_.instance -ceq $token})
    if($selection.Count -ne 1){throw 'Unknown instance'}
    $item=$selection[0]
    $candidate=Get-Process -Id $item.processId -ErrorAction Stop
    try {
        # Retain this exact process handle through validation and exit. Never kill a process tree.
        $null=$candidate.Handle
        $path=$candidate.Path
        if($candidate.HasExited -or $candidate.SessionId -ne $sessionNumber -or
           $path -notin @($exe,$plusExe) -or [IO.Path]::GetFileName($path) -ne $item.image -or
           $candidate.StartTime.ToUniversalTime().ToString('o') -cne $item.startedUtc){throw 'Instance changed'}
        $expected=if($path -eq $exe){$hash}else{$plusHash}
        if((Get-FileHash -LiteralPath $path).Hash -ne $expected){throw 'Unverified executable'}
        if($candidate.HasExited -or (NowSeconds) -ge [long]$q.expires){throw 'Exited or expired'}
        $candidate.Kill()
        if(!$candidate.WaitForExit(5000)){throw 'Exit not confirmed'}
    } finally { $candidate.Dispose() }
}
function Get-ConnectPresence {
    # Diagnostic only. Process visibility cannot prove sign-in or online status.
    try {
        $matchesFound=@(Get-Process -Name upc,UbisoftConnect -ErrorAction SilentlyContinue|Where-Object {$_.SessionId -eq $sessionNumber})
        return ($matchesFound.Count -gt 0)
    } catch {return $null}
}
function Publish {
    $s=[ordered]@{watcherId=$watcher;runId=$run;state=$state;seq=$seq;requestId=$last;reply=$reply;at=(NowSeconds);build=$hash;protocol=5;captureId=$capture.id;connectProcess=(Get-ConnectPresence);launchExited=if($launcher){$launcher.HasExited}else{$null};instances=$instanceList;listedAt=$listedAt;restorePending=[IO.File]::Exists($settingsBackup);testPid=if($game){$game.Id}else{0}}
    # Readers over SMB can briefly prevent replacement. Retry the snapshot only.
    $json=$s|ConvertTo-Json -Depth 4 -Compress
    for($attempt=0;$attempt -lt 12;$attempt++){
        try{
            [IO.File]::WriteAllText("$box\$watcher.tmp",$json)
            if([IO.File]::Exists("$box\status.json")){[IO.File]::Replace("$box\$watcher.tmp","$box\status.json","$box\$watcher.bak")}
            else{[IO.File]::Move("$box\$watcher.tmp","$box\status.json")}
            return
        }catch{
            $cause=$_.Exception.GetBaseException()
            if(($cause.HResult -band 65535) -notin 32,33,1175,1176,1177 -or $attempt -eq 11){throw}
            if(!$attempt){Write-WatcherEvent "status retry $($cause.Message)"}
            Start-Sleep -Milliseconds 100
        }
    }
}
function Send-TestText($request,[IntPtr]$window,$snapshot) {
    if(!$snapshot -or $snapshot.handle -ne $window -or $snapshot.pid -ne $game.Id -or
       $snapshot.run -cne $run -or (NowSeconds)-$snapshot.at -gt 180 -or $request.captureId -isnot [string] -or $request.captureId -cne $snapshot.id){
        throw 'Capture this test window again before typing'
    }
    if($request.text -isnot [string] -or $request.text.Contains([char]0) -or
       $request.textMode -isnot [string] -or $request.textMode -cnotin 'chars','keys' -or
       ($request.backspaces -isnot [int] -and $request.backspaces -isnot [long]) -or
       $request.backspaces -lt 0 -or $request.backspaces -gt 128 -or
       (!$request.text.Length -and !$request.backspaces)){throw 'Invalid text request'}
    # A heartbeat must not look like the final acknowledgement.
    $reply='typing'
    $beat=NowSeconds
    $keys=$request.textMode -ceq 'keys'
    $chunk=if($keys){4}else{32}
    $left=[int]$request.backspaces
    $pos=0
    while($left -or $pos -lt $request.text.Length){
        if((NowSeconds)-$beat -ge 2){Publish;$beat=NowSeconds}
        $current=Get-TestWindow
        if([IntPtr]$current.Handle -ne $window -or [InGameTestDesktopHost]::ObjectName($desk) -cne $name){
            throw 'Test window changed during input'
        }
        $erase=[Math]::Min(4,$left)
        $n=if($erase){0}else{[Math]::Min($chunk,($request.text.Length-$pos))}
        if($n -and [char]::IsHighSurrogate($request.text[$pos+$n-1]) -and $pos+$n -lt $request.text.Length){$n++}
        [ScenarioTestWindow]::TypeText($name,$window,$game.Id,$request.text.Substring($pos,$n),$keys,$erase)
        $pos+=$n
        $left-=$erase
    }
}
function Get-TestWindow {
    if($desk -eq [IntPtr]::Zero -or [InGameTestDesktopHost]::InputDesktop() -ne $inputName -or $inputName -eq $name){throw 'Desktop changed'}
    $wins=@([InGameTestDesktopHost]::Windows($desk)|Where-Object {$_.Title -eq 'Anno 1800'})
    if($wins.Count -ne 1){throw 'Expected exactly one Anno window'}
    $p=Get-Process -Id $wins[0].Pid
    if($p.Path -ne $exe -or $p.StartTime -lt $started -or [InGameTestDesktopHost]::HasInputWindow($p.Id)){throw 'Unowned window'}
    if($game -and ($game.HasExited -or $p.Id -ne $game.Id -or $p.StartTime -ne $game.StartTime)){throw 'Game changed'}
    return $wins[0]
}
try {
    # On a local restart, only reconnect to the previous isolated test desktop.
    $existing=@(Get-Process Anno1800,Anno1800_plus -ErrorAction SilentlyContinue)
    if($existing.Count){
      try {
        if($existing.Count -ne 1 -or $existing[0].Path -ne $exe){throw 'Unexpected active game'}
        $old=Get-Content -LiteralPath "$box\status.json" -Raw|ConvertFrom-Json
        if($old.runId -cnotmatch '^[0-9a-f]{32}$' -or $old.state -notin 'window','starting','check-launch','offline' -or $old.build -ne $hash){throw 'No prior test run'}
        $run=$old.runId
        $name='AnnoTest'+$run
        $inputName=[InGameTestDesktopHost]::InputDesktop()
        $desk=[ScenarioTestWindow]::OpenDesktopW($name,0,$false,0x1ff)
        if(!$desk -or [InGameTestDesktopHost]::ObjectName($desk) -cne $name){throw 'Missing test desktop'}
        $started=$existing[0].StartTime
        $w=Get-TestWindow
        if($w.Pid -ne $existing[0].Id){throw 'Wrong test process'}
        $game=$existing[0];$null=$game.Handle;$state='window'
      }catch{
        # Non-test games can be listed and ended but never receive capture, click or key requests.
        if($desk -ne [IntPtr]::Zero){[void][InGameTestDesktopHost]::CloseDesktop($desk)}
        $desk=[IntPtr]::Zero;$run='';$game=$null;$state='idle'
        Write-WatcherWarning "No isolated test window recovered: $($_.Exception.Message). Use instances to inspect active games."
      }
    }
    Write-Host 'Anno test watcher active. Only trusted testers may write channel. Ctrl+C ends the watcher.'
    Write-WatcherEvent "ready watcher=$watcher"
    $lastReadFault=0
    $lastBeat=0
    while(!$quit){
        $now=NowSeconds
        if($game -and $game.HasExited){
            [InGameTestDesktopHost]::CloseDesktop($desk)|Out-Null
            $desk=[IntPtr]::Zero;$game=$null;$run='';$state='idle';$lastBeat=0
        }
        if($state -in 'starting','check-launch'){
            try{
                $w=Get-TestWindow
                $game=Get-Process -Id $w.Pid
                $null=$game.Handle
                $state='window';$lastBeat=0
            }catch{
                if($state -eq 'starting' -and (Get-Date) -gt $started.AddMinutes(6)){
                    $state='check-launch';$reply='No isolated window identified'
                    Write-WatcherWarning "$reply : $($_.Exception.Message)"
                }
            }
        }
        if($now-$lastBeat -ge 2){Publish;$lastBeat=$now}
        Start-Sleep -Milliseconds 400
        try{
            $file=Get-Item -LiteralPath "$box\request.json" -ErrorAction SilentlyContinue
            if(!$file -or $file.Length -gt 65536){continue}
            $q=[IO.File]::ReadAllText($file.FullName)|ConvertFrom-Json
            $now=NowSeconds
            if($q -is [array] -or [string]$q.watcherId -cne $watcher -or [string]$q.runId -cne $run -or
                [string]$q.id -cnotmatch '^[a-f0-9]{32}$' -or [long]$q.seq -ne ($seq+1) -or
                [long]$q.expires -le $now -or [long]$q.expires -gt ($now+90)){continue}
        }catch{
            if($now-$lastReadFault -ge 30){
                Write-WatcherEvent "request read failed: $($_.Exception.Message)"
                $lastReadFault=$now
            }
            continue
        }
        # A capture authorizes one subsequent text request for this exact window.
        $snapshot=$capture
        $capture=$null
        $seq++;$last=[string]$q.id;$reply='ok'
        try{
            switch -CaseSensitive ([string]$q.op){
                'instances' {
                    $instanceList=@(Get-AnnoInstances)
                    $listedAt=NowSeconds
                }
                'terminate' {
                    try { Stop-AnnoInstance $q.instance }
                    finally { $instanceList=@();$listedAt=0 }
                    if(($game -and $game.HasExited) -or
                       ($state -in 'starting','check-launch' -and !(Get-Process Anno1800,Anno1800_plus -ErrorAction SilentlyContinue))){
                        if($desk -ne [IntPtr]::Zero){[void][InGameTestDesktopHost]::CloseDesktop($desk)}
                        $desk=[IntPtr]::Zero;$game=$null;$run='';$state='idle'
                    }
                }
                'diagnose' {
                    if($state -ne 'window'){throw 'No test window'}
                    $w=Get-TestWindow
                    $report=& "$PSScriptRoot\Check-Anno.ps1" $GameRoot
                    if($report.pid -ne $game.Id -or $report.run -ne $run){throw 'Stale game report'}
                }
                'windowed' { Set-TestWindowProfile $false }
                'restore' { Set-TestWindowProfile $true }
                'retry' {
                    # A launcher can exit without handing off to a game. Never retry automatically.
                    if($state -notin 'starting','check-launch' -or $game -or !$launcher -or
                       !$launcher.HasExited -or (Get-Date) -lt $started.AddMinutes(2) -or
                       (Get-Process Anno1800,Anno1800_plus -ErrorAction SilentlyContinue)){throw 'Launch still active'}
                    if($desk -eq [IntPtr]::Zero -or [InGameTestDesktopHost]::ObjectName($desk) -cne $name -or
                       [InGameTestDesktopHost]::InputDesktop() -ne $inputName -or $name -eq $inputName){throw 'Desktop changed'}
                    $started=Get-Date
                    $launcher=[InGameTestDesktopHost]::Start($exe,'',(Split-Path $exe),$name)
                    $state='starting'
                }
                'abandon' {
                    if($state -notin 'starting','check-launch' -or $game -or !$launcher -or !$launcher.HasExited -or
                       (Get-Process Anno1800,Anno1800_plus -ErrorAction SilentlyContinue)){throw 'Active launch'}
                    [void][InGameTestDesktopHost]::CloseDesktop($desk)
                    $desk=[IntPtr]::Zero;$launcher=$null;$run='';$state='idle'
                }
                'start' {
                    if($state -ne 'idle' -or (Get-Process Anno1800,Anno1800_plus -ErrorAction SilentlyContinue)){throw 'Busy'}
                    $inputName=[InGameTestDesktopHost]::InputDesktop()
                    $new=[guid]::NewGuid().ToString('N');$name='AnnoTest'+$new
                    $desk=[InGameTestDesktopHost]::CreateDesktopW($name,[IntPtr]::Zero,[IntPtr]::Zero,0,0x1ff,[IntPtr]::Zero)
                    if($desk -eq [IntPtr]::Zero){throw 'Desktop unavailable'}
                    $started=Get-Date
                    try{$launcher=[InGameTestDesktopHost]::Start($exe,'',(Split-Path $exe),$name)}
                    catch{[InGameTestDesktopHost]::CloseDesktop($desk)|Out-Null;$desk=[IntPtr]::Zero;throw}
                    $run=$new;$state='starting'
                }
                'quit' {if($state -ne 'idle'){throw 'Exit the game first'};if([IO.File]::Exists($settingsBackup)){Set-TestWindowProfile $true};$quit=$true}
                default {
                    if($state -ne 'window'){throw 'No test window'}
                    $w=Get-TestWindow
                    $hw=[IntPtr]$w.Handle
                    switch -CaseSensitive ([string]$q.op){
                        'capture' {
                            [ScenarioTestWindow]::Capture($name,$hw,"$box\$watcher.bmp")
                            if([IO.File]::Exists("$box\window.bmp")){[IO.File]::Replace("$box\$watcher.bmp","$box\window.bmp","$box\previous.bmp")}
                            else{[IO.File]::Move("$box\$watcher.bmp","$box\window.bmp")}
                            $capture=@{id=$last;run=$run;handle=$hw;pid=$game.Id;at=(NowSeconds)}
                        }
                        'type' {Send-TestText $q $hw $snapshot}
                        'click' {[ScenarioTestWindow]::Click($name,$hw,[int]$q.x,[int]$q.y)}
                        'escape' {[ScenarioTestWindow]::Escape($name,$hw)}
                        {$_ -in 'stop','close'} {[ScenarioTestWindow]::CloseGame($name,$hw)}
                        default {throw 'Unknown action'}
                    }
                }
            }
        }catch{$reply=$_.Exception.Message;Write-WatcherEvent "request failed line $($_.InvocationInfo.ScriptLineNumber) $reply";Write-Warning $reply}
        if($reply -eq 'ok'){Write-WatcherEvent "completed $($q.op)"}
        Publish
    }
}catch{
    Write-WatcherEvent "loop failed line $($_.InvocationInfo.ScriptLineNumber) $($_.Exception.GetBaseException().Message)"
    throw
}finally{
    Write-WatcherEvent "stopping quit=$quit"
    if($desk -ne [IntPtr]::Zero){[InGameTestDesktopHost]::CloseDesktop($desk)|Out-Null}
    if($state -eq 'idle' -and [IO.File]::Exists($settingsBackup)){try{Set-TestWindowProfile $true}catch{Write-WatcherWarning "Restore failed: $($_.Exception.Message)"}}
    if(!$quit -and $reply -eq 'ok'){$reply='Unexpected exit. See watcher.log'}
    $state='offline';try{Publish}finally{$mutex.ReleaseMutex();$mutex.Dispose()}
}

}catch{
    Write-WatcherEvent "fatal line $($_.InvocationInfo.ScriptLineNumber) $($_.Exception.GetBaseException().Message)"
    throw
}
