$ErrorActionPreference='Stop'
$root=(Resolve-Path "$PSScriptRoot/../AnnoTestWatcher").Path
$text=[IO.File]::ReadAllText("$root/Watch.ps1")
$begin=$text.IndexOf("                'retry' {")
$end=$text.IndexOf("                'start' {",$begin)
$mock=@'
public static class SimulatedWatcherDesktop {
 public static int Starts, Closes;
 public static string InputDesktop(){return "Default";}
 public static string ObjectName(System.IntPtr h){return "AnonTest";}
 public static bool CloseDesktop(System.IntPtr h){Closes++;return true;}
 public static object Start(string a,string b,string c,string d){Starts++;return new object();}
}
'@
Add-Type -TypeDefinition $mock
$block=$text.Substring($begin,$end-$begin).Replace('[InGameTestDesktopHost]','[SimulatedWatcherDesktop]').Replace('Get-Process Anno1800,Anno1800_plus -ErrorAction SilentlyContinue','$active')
$action=[scriptblock]::Create('switch($op){'+$block+'}')
$desk=[IntPtr]1;$inputName='Default';$name='AnonTest';$exe='C:\fixture\dummy.exe';$game=$null
$started=(Get-Date).AddMinutes(-4);$launcher=@{HasExited=$true};$state='starting'
foreach($op in 'retry','abandon'){
    $active=$true
    try{. $action;throw 'unexpected'}catch{if($_.Exception.Message -notin 'Active launch','Launch still active'){throw}}
    $active=$false;$launcher.HasExited=$false
    try{. $action;throw 'unexpected'}catch{if($_.Exception.Message -notin 'Active launch','Launch still active'){throw}}
    $launcher.HasExited=$true
}
$op='retry';. $action
$op='abandon';$launcher=@{HasExited=$true};. $action
if($state -ne 'idle' -or [SimulatedWatcherDesktop]::Starts -ne 1 -or [SimulatedWatcherDesktop]::Closes -ne 1){throw 'bad recovery'}
'Recovery guards passed'