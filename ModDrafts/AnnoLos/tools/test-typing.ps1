# Local protocol test. No actual watcher, desktop or window.
$ErrorActionPreference='Stop'
$root=(Resolve-Path "$PSScriptRoot/..").Path
$src="$root/AnnoTestWatcher"
foreach($path in "$src/Watch.ps1","$root/Send.ps1"){
    $issue=$null
    $ast=[Management.Automation.Language.Parser]::ParseFile($path,[ref]$null,[ref]$issue)
    if($issue){throw $issue}
    if($path -like '*Watch.ps1'){
        $fn=$ast.Find({param($n) $n -is [Management.Automation.Language.FunctionDefinitionAst] -and $n.Name -eq 'Send-TestText'},$true)

    }
}
Add-Type -Path "$src/Window.cs"
if(![ScenarioTestWindow].GetMethod('TypeText')){throw 'Missing entry'}
Add-Type -TypeDefinition @"
using System;
public class InGameTestDesktopHost {
    public static string ObjectName(IntPtr d) {return "testdesktop";}
}
public class Recorder {
    public static string Value="";
    public static int Erased,Calls;
    public static bool Keys;
    public static void TypeText(string name,IntPtr w,int pid,string text,bool keys,int erase) {
        if(w.ToInt64()!=12 || pid!=901 || name!="testdesktop")throw new Exception("Window");
        if(text.Length>0 && Char.IsHighSurrogate(text[text.Length-1]))throw new Exception("Split surrogate");
        Calls++; Value+=text; Erased+=erase; Keys=keys;
    }
}
"@
# Substitute only the output sink in the parsed function.
. ([scriptblock]::Create($fn.Extent.Text.Replace('[ScenarioTestWindow]','[Recorder]')))
$desk=[IntPtr]1
$game=@{Id=901}
$name='testdesktop'
$run=[guid]::NewGuid().ToString('N')
$tag=[guid]::NewGuid().ToString('N')
$clock=300
function NowSeconds { $script:clock++; return $script:clock }
function Publish { if($reply -ne 'typing'){throw 'Premature acknowledgement'} }
$snapshot=@{id=$tag;at=300;pid=901;handle=[IntPtr]12;run=$run}
$change=$false
function Get-TestWindow {if($change -and [Recorder]::Calls){return @{Handle=13}};return @{Handle=12}}
function Assert-Rejected([scriptblock]$body){
    try {& $body} catch {return}
    throw 'Unexpected success'
}
# Run the real translation logic with a memory-only Win32 substitute.
$cs=Get-Content "$src/Window.cs" -Raw
$body=$cs.Substring($cs.IndexOf('    static uint CheckOwner'))
$body=$body.Substring(0,$body.IndexOf('    public static void Escape'))
Add-Type -TypeDefinition (@"
using System;
public class InputMock {
    public static string Log="";
    public static int Owner=901;
    static void Run(string desk,Action a){a();}
    static uint GetWindowThreadProcessId(IntPtr w,out uint pid){pid=(uint)Owner;return 7;}
    static IntPtr GetKeyboardLayout(uint t){return IntPtr.Zero;}
    static short VkKeyScanExW(ushort c){return -1;}
    static short VkKeyScanExW(ushort c,IntPtr l){return c==97?(short)65:c==65?(short)321:(short)-1;}
    static uint MapVirtualKeyExW(uint c,uint k,IntPtr l){return 1;}
    static void Post(IntPtr w,uint m,int k,int p){Log+=m+"/"+k+",";}
"@ + $body.Replace('Thread.Sleep','System.Threading.Thread.Sleep')+"}")
[InputMock]::TypeText('mock',[IntPtr]12,901,("aA"+[char]0x20ac),$true,1)
if([InputMock]::Log -cne '256/8,257/8,256/65,257/65,256/16,256/65,257/65,257/16,258/8364,'){throw 'Key translation'}
[InputMock]::Log=''
[InputMock]::TypeText('mock',[IntPtr]12,901,([char]::ConvertFromUtf32(0x1f680)),$false,0)
if([InputMock]::Log -cne '258/55357,258/56960,'){throw 'Surrogates'}
[InputMock]::Owner=666
Assert-Rejected {[InputMock]::TypeText('mock',[IntPtr]12,901,'abc',$false,0)}
$channel=New-Item -ItemType Directory -Path "$root/out/$run"
$state=@{at=[DateTimeOffset]::UtcNow.ToUnixTimeSeconds();state='window';seq=24;testPid=901;protocol=5;watcherId='fake';runId=$run;requestId=$tag;captureId=$tag}
function Set-TestStatus {[IO.File]::WriteAllText("$channel/status.json",($state|ConvertTo-Json -Compress))}
function Start-Sleep([int]$Milliseconds) {
    $request=[IO.File]::ReadAllText("$channel/request.json")|ConvertFrom-Json
    if($request.seq -ne 25 -or $request.op -cne 'type' -or $request.runId -cne $run){throw 'Bad request'}
    Send-TestText $request ([IntPtr]12) $snapshot
    $state.requestId=$request.id
    $state.reply='ok'
    $state.captureId=''
    Set-TestStatus
}
Set-TestStatus
$sample=('a'*31)+[char]::ConvertFromUtf32(0x1f680)+[char]0xfc+" & ' "+[char]34+[char]10+[char]9+'$test'
& "$root/Send.ps1" type -Channel $channel.FullName -Text $sample -Backspaces 18 -CaptureId $tag|Out-Null
if([Recorder]::Value -cne $sample -or [Recorder]::Erased -ne 18 -or [Recorder]::Keys){throw 'Text mismatch'}
Assert-Rejected {& "$root/Send.ps1" type -Channel $channel.FullName -Text 'repeat'}
$state.captureId=$tag;$state.requestId=$tag;Set-TestStatus
Assert-Rejected {& "$root/Send.ps1" type -Channel $channel.FullName -Text 'old' -CaptureId 'stale'}
$state.protocol=4;Set-TestStatus
Assert-Rejected {& "$root/Send.ps1" type -Channel $channel.FullName -Text 'old'}
$req=@{text='test123';textMode='keys';backspaces=0;captureId=$tag}
[Recorder]::Value=''
Send-TestText $req ([IntPtr]12) $snapshot
if([Recorder]::Value -cne 'test123' -or ![Recorder]::Keys){throw 'Keys'}
Assert-Rejected {Send-TestText $req ([IntPtr]13) $snapshot}
Assert-Rejected {Send-TestText $req ([IntPtr]12) $null}
${snapshot}.at=0
Assert-Rejected {Send-TestText $req ([IntPtr]12) $snapshot}
$snapshot.at=$clock
$change=$true;[Recorder]::Calls=0
Assert-Rejected {Send-TestText $req ([IntPtr]12) $snapshot}
if([Recorder]::Calls -ne 1){throw 'Changed window'}
foreach($file in 'request.json','status.json'){
    [IO.File]::Delete((Join-Path $channel.FullName $file))
}
[IO.Directory]::Delete($channel.FullName)
"PASS $($PSVersionTable.PSVersion) transport, unicode, backspaces, keys, stale capture, old watcher, changed target"
