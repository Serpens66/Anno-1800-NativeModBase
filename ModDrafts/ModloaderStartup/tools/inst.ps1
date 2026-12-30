# inst.ps1 on|off   puts ASI loader, host and NativeFixes into the game folder, or removes exactly these again
param([ValidateSet('on','off')][string]$do,[int]$option=1)
$ErrorActionPreference='Stop'; $t=$PSScriptRoot; $o=(New-Item -ItemType Directory -Force "$t\..\out").FullName; Set-Location $o; . "$t\..\..\_shared\config.ps1"; $b=$cfg.bin
if(Get-Process Anno1800,Anno1800_plus -EA Ignore){throw 'Anno laeuft'}
if($do -eq 'on'){
  if(!(Test-Path "$o\installed")){foreach($x in 'version.dll','scripts','NativeModBase'){if(Test-Path "$b\$x"){throw "vorhanden: $x"}}; New-Item "$o\installed"|Out-Null}
  New-Item -ItemType Directory -Force "$b\scripts","$b\NativeModBase\modules"|Out-Null
  Copy-Item $cfg.loader $b
  Copy-Item "$o\build\NativeModBase\Release\NativeModBase.asi" "$b\scripts"
  Copy-Item "$o\build\NativeFixes\Release\NativeFixes.dll" "$b\NativeModBase\modules"
  $i=[IO.File]::ReadAllText("$o\build\NativeFixes\Release\NativeFixes.ini").Replace('FirstModPass=1',"FirstModPass=$option"); [IO.File]::WriteAllText("$b\NativeModBase\modules\NativeFixes.ini",$i)
} elseif(Test-Path "$o\installed"){
  Remove-Item "$b\version.dll"; Remove-Item "$b\scripts","$b\NativeModBase" -Recurse; Remove-Item "$o\installed"
}
Get-ChildItem $b -Name
