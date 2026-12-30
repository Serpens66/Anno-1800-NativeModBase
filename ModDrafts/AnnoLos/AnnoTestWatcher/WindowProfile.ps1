# Only the fixed window profile is configurable. Keep the backup outside the share.
$settingsFile=Join-Path ([Environment]::GetFolderPath('MyDocuments')) 'Anno 1800\config\engine.ini'
$settingsBackup="$settingsFile.AnnoTestWatcher.original"
$windowKeys=[ordered]@{FullscreenType='0';ScreenXSize='1600';ScreenYSize='900';NoWindowFrame='false'}
function Read-WindowFields([string]$text) {
    $values=@{}
    foreach($key in $windowKeys.Keys){
        $m=[regex]::Matches($text,'("'+$key+'"\s*:\s*)([0-9]+|true|false)(?=\s*[,}])')
        if($m.Count -ne 1){throw "Missing or ambiguous window setting $key"}
        $values[$key]=$m[0].Groups[2].Value
    }
    return $values
}
function Set-TestWindowProfile([bool]$restore) {
    if($state -ne 'idle' -or (Get-Process Anno1800,Anno1800_plus -ErrorAction SilentlyContinue)){throw 'Exit Anno first'}
    $backupExists=[IO.File]::Exists($settingsBackup)
    if($restore -ne $backupExists){throw 'Check outstanding settings backup'}
    $utf=[Text.UTF8Encoding]::new($false,$true)
    $original=[IO.File]::ReadAllBytes($settingsFile)
    $text=$utf.GetString($original)
    if($text.Contains([char]0)){throw 'Unsupported config encoding'}
    $current=Read-WindowFields $text
    $desired=$windowKeys
    if($restore){
        $desired=Read-WindowFields ($utf.GetString([IO.File]::ReadAllBytes($settingsBackup)))
        foreach($key in $windowKeys.Keys){
            if($current[$key] -ne $windowKeys[$key] -and $current[$key] -ne $desired[$key]){throw "Window setting changed externally: $key"}
        }
    }
    foreach($key in $windowKeys.Keys){
        $text=[regex]::Replace($text,'("'+$key+'"\s*:\s*)([0-9]+|true|false)','${1}'+$desired[$key])
    }
    $temp="$settingsFile.$([guid]::NewGuid().ToString('N')).tmp"
    [IO.File]::WriteAllBytes($temp,$utf.GetBytes($text))
    if([Convert]::ToBase64String($original) -ne [Convert]::ToBase64String([IO.File]::ReadAllBytes($settingsFile))){throw 'Config changed during edit'}
    if(!$restore){[IO.File]::Copy($settingsFile,$settingsBackup)}
    [IO.File]::Replace($temp,$settingsFile,"$temp.old")
    if($utf.GetString([IO.File]::ReadAllBytes($settingsFile)) -ne $text){throw 'Settings verification failed'}
    [IO.File]::Delete("$temp.old")
    if($restore){[IO.File]::Delete($settingsBackup)}
}
