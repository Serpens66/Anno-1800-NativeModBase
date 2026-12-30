param([Parameter(Mandatory)][ValidateSet('log','status','retry','abandon','instances','terminate','diagnose','windowed','restore','start','capture','click','type','escape','stop','close','quit')][string]$Action,
[string]$Channel,[int]$X=-1,[int]$Y=-1,[string]$Instance,
[AllowEmptyString()][string]$Text,[ValidateSet('chars','keys')][string]$TextMode='chars',
[ValidateRange(0,128)][int]$Backspaces=0,[string]$CaptureId)
$ErrorActionPreference='Stop'
if(!$Channel){
    # The share of the second computer is private, it lives in the ignored local.json
    $local="$PSScriptRoot\..\local.json"
    if(Test-Path -LiteralPath $local){$Channel=(Get-Content -LiteralPath $local -Raw -Encoding UTF8|ConvertFrom-Json).client.channel}
    if(!$Channel){throw 'Pass -Channel or set client.channel in ModDrafts/local.json'}
}
function Read-State {
    # The publisher replaces the file every heartbeat. Never resend a dispatched action on a read conflict.
    for($attempt=0;$attempt -lt 12;$attempt++){
        try{
            $fs=[IO.File]::Open("$Channel\status.json",[IO.FileMode]::Open,[IO.FileAccess]::Read,([IO.FileShare]::ReadWrite -bor [IO.FileShare]::Delete))
            try{
                $reader=[IO.StreamReader]::new($fs)
                try{$json=$reader.ReadToEnd()}finally{$reader.Dispose()}
            }finally{$fs.Dispose()}
            return ($json|ConvertFrom-Json)
        }catch [IO.IOException]{
            if($attempt -eq 11){throw}
            Start-Sleep -Milliseconds 80
        }
    }
}
if($Action -eq 'log'){
    $root=Split-Path -Parent $Channel
    $main=Join-Path $root 'watcher.log'
    if(Test-Path -LiteralPath $main){Get-Content -LiteralPath $main -Encoding UTF8 -Tail 30}
    $recent=Get-ChildItem -LiteralPath $root -Filter 'watcher-error-*.log' -File|Where-Object {$_.Length -gt 0}|Sort-Object LastWriteTime -Descending|Select-Object -First 1
    if($recent){
        Write-Output "Latest stderr ($($recent.LastWriteTime), $($recent.Name))"
        Get-Content -LiteralPath $recent.FullName -Encoding OEM -Tail 30
    }
    if(!(Test-Path -LiteralPath $main) -and !$recent){Write-Output 'No recorded watcher log yet.'}
    return
}
$s=Read-State
$now=[DateTimeOffset]::UtcNow.ToUnixTimeSeconds()
if($Action -eq 'status'){$s;return}
if([Math]::Abs($now-$s.at) -gt 10 -or $s.state -eq 'offline'){throw 'Watcher unavailable or clocks differ'}
if($s.reply -eq 'typing'){throw 'Text request still running. Inspect status before continuing.'}
$id=[guid]::NewGuid().ToString('N')
$q=@{watcherId=$s.watcherId;runId=$s.runId;seq=($s.seq+1);id=$id;op=$Action.ToLowerInvariant();expires=($now+25);x=$X;y=$Y}
if($Action -eq 'type'){
    if($s.protocol -lt 5){throw 'Restart the updated watcher first'}
    if($s.state -ne 'window' -or !$s.testPid -or !$s.runId -or !$s.captureId -or
       $s.captureId -cne $s.requestId -or ($CaptureId -and $CaptureId -cne $s.captureId)){
        throw 'Focus the field and capture the isolated game first'
    }
    if((!$Text.Length -and !$Backspaces) -or $Text.Contains([char]0)){throw 'Expected text or backspaces, without NUL'}
    $q.captureId=$s.captureId
    $q.text=$Text
    $q.textMode=$TextMode.ToLowerInvariant()
    $q.backspaces=$Backspaces
    if([Text.Encoding]::UTF8.GetByteCount(($q|ConvertTo-Json -Compress)) -gt 65536){throw 'Split this text into smaller requests'}
}
if($Action -in 'retry','abandon' -and $s.protocol -lt 4){throw 'Restart the updated watcher first'}
if($Action -in 'instances','terminate' -and $s.protocol -lt 3){throw 'Restart the updated watcher first'}
if($Action -eq 'terminate'){
    if($Instance -cnotmatch '^[a-f0-9]{32}$' -or ($now-$s.listedAt) -gt 60 -or
       @($s.instances|Where-Object {$_.instance -ceq $Instance}).Count -ne 1){throw 'Select one fresh instance'}
    $q.instance=$Instance
}
[IO.File]::WriteAllText("$Channel\$id.tmp",($q|ConvertTo-Json -Compress))
# A sharing violation can occur while the watcher reads its last request.
# Retry only the same unpublished file, never generate a second sequence number.
for($attempt=0;$attempt -lt 8;$attempt++){
    try {
        if([IO.File]::Exists("$Channel\request.json")){[IO.File]::Replace("$Channel\$id.tmp","$Channel\request.json","$Channel\previous.json")}
        else{[IO.File]::Move("$Channel\$id.tmp","$Channel\request.json")}
        break
    }catch [IO.IOException]{
        if(![IO.File]::Exists("$Channel\$id.tmp")){break}
        if($attempt -eq 7){throw}
        $current=Read-State
        if($current.requestId -eq $id){break}
        if($current.watcherId -ne $s.watcherId -or $current.runId -ne $s.runId -or $current.seq -ne $s.seq){throw 'Channel changed'}
        Start-Sleep -Milliseconds 100
    }
}
$polls=if($Action -eq 'type'){100+[int][Math]::Ceiling(($Text.Length+$Backspaces)*0.75)}else{100}
for($i=0;$i -lt $polls;$i++){
    Start-Sleep -Milliseconds 300
    $s=Read-State
    if($s.requestId -eq $id -and $s.watcherId -eq $q.watcherId){
        if($s.reply -eq 'typing'){continue}
        if($s.reply -ne 'ok'){throw $s.reply}
        $s;return
    }
}
throw 'No acknowledgement. Inspect status before retrying.'
