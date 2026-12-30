# Host side: Connect and Anno on one hidden desktop of their own. Window messages only, nothing global.
# new | connect | game | windows, then click/rclick/sclick/move/up/drag/wheel/key/alt/esc/size/show/close. -t uc: Connect instead of the game. Picture: H.jpg or U.jpg
param([string]$a,[string]$t='game',[int]$x=-1,[int]$y=-1,[int]$wait=2,[string]$n,[int]$x2=-1,[int]$y2=-1,[switch]$full)
$ErrorActionPreference='Stop'; . "$PSScriptRoot\config.ps1"
$aw="$drafts\AnnoLos\AnnoTestWatcher"; $launcher=$cfg.launcher; $bin=$cfg.bin
$src=(Get-Content "$aw\Window.cs" -Raw) -replace '(SetThreadDesktop\(handle\)\) throw new Win32Exception\(\);)','$1 if(Dpi) SetThreadDpiAwarenessContext(new IntPtr(-4));'; if($src -notmatch 'if\(Dpi\)'){throw 'Window.cs geaendert'}
$src=$src -replace 'public static class ScenarioTestWindow \{','public static class ScenarioTestWindow { public static bool Dpi; [DllImport("user32.dll")] static extern IntPtr SetThreadDpiAwarenessContext(IntPtr c); [DllImport("user32.dll")] static extern bool ShowWindowAsync(IntPtr w,int c); [DllImport("user32.dll",CharSet=CharSet.Unicode)] static extern int GetClassNameW(IntPtr w,System.Text.StringBuilder s,int n); [DllImport("user32.dll")] static extern bool IsWindowVisible(IntPtr w);
 public static string Info(string d,IntPtr w){string s="";Run(d,delegate(){var b=new System.Text.StringBuilder(200);GetClassNameW(w,b,200);Rect r;GetClientRect(w,out r);s=b+"|"+IsWindowVisible(w)+"|"+r.Right+"x"+r.Bottom;});return s;}
 [DllImport("user32.dll")] static extern bool SetWindowPos(IntPtr w,IntPtr a,int x,int y,int cx,int cy,uint f); [DllImport("user32.dll")] static extern bool GetWindowRect(IntPtr w,out Rect r);
 public static void Size(string d,IntPtr w,int cx,int cy){Run(d,delegate(){Rect a,c;GetWindowRect(w,out a);GetClientRect(w,out c);SetWindowPos(w,IntPtr.Zero,0,0,cx+(a.Right-a.Left-c.Right),cy+(a.Bottom-a.Top-c.Bottom),0x4614);});}
 public static void Show(string d,IntPtr w,int c){Run(d,delegate(){ShowWindowAsync(w,c);});}
 public static void RClick(string d,IntPtr w,int x,int y){Run(d,delegate(){int p=(y<<16)|x;Post(w,0x200,0,p);Thread.Sleep(120);Post(w,0x204,2,p);Thread.Sleep(70);Post(w,0x205,0,p);});}
 public static void Drag(string d,IntPtr w,int x,int y,int x2,int y2){Run(d,delegate(){Post(w,0x200,0,(y<<16)|x);Thread.Sleep(400);Post(w,0x201,1,(y<<16)|x);Thread.Sleep(250);for(int i=1;i<=12;i++){int p=((y+(y2-y)*i/12)<<16)|(x+(x2-x)*i/12);Post(w,0x200,1,p);Thread.Sleep(90);}Thread.Sleep(900);});}
 public static void Up(string d,IntPtr w,int x,int y){Run(d,delegate(){Post(w,0x202,0,(y<<16)|x);});}
 public static void Move(string d,IntPtr w,int x,int y){Run(d,delegate(){Post(w,0x200,0,(y<<16)|x);});}
 [DllImport("user32.dll")] static extern bool ClientToScreen(IntPtr w,ref Pt p); [StructLayout(LayoutKind.Sequential)] public struct Pt { public int X,Y; }
 public static void Wheel(string d,IntPtr w,int x,int y,int steps){Run(d,delegate(){Pt s;s.X=x;s.Y=y;ClientToScreen(w,ref s);Post(w,0x200,0,(y<<16)|x);Thread.Sleep(300);for(int i=0;i<Math.Abs(steps);i++){Post(w,0x20a,(steps>0?120:-120)<<16,(s.Y<<16)|(s.X&0xffff));Thread.Sleep(200);}});}
 public static void AltKey(string d,IntPtr w,int vk,int scan){Run(d,delegate(){Post(w,0x104,0x12,0x20380001);Thread.Sleep(70);Post(w,0x104,vk,0x20000001|(scan<<16));Thread.Sleep(90);Post(w,0x105,vk,unchecked((int)0xE0000001)|(scan<<16));Thread.Sleep(50);Post(w,0x101,0x12,unchecked((int)0xC0380001));});}
 public static void SClick(string d,IntPtr w,int x,int y){Run(d,delegate(){uint pid;uint t=GetWindowThreadProcessId(w,out pid);uint me=GetCurrentThreadId();int p=(y<<16)|x;Post(w,0x200,0,p);Thread.Sleep(150);if(!AttachThreadInput(me,t,true))throw new Exception("attach");try{var b=new byte[256];GetKeyboardState(b);var o=(byte[])b.Clone();b[0x10]=0x80;b[0xA0]=0x80;SetKeyboardState(b);Post(w,0x201,5,p);Thread.Sleep(80);SetKeyboardState(b);Post(w,0x202,4,p);Thread.Sleep(1800);SetKeyboardState(o);}finally{AttachThreadInput(me,t,false);}});}
 [DllImport("kernel32.dll")] static extern uint GetCurrentThreadId(); [DllImport("user32.dll")] static extern bool AttachThreadInput(uint a,uint b,bool c); [DllImport("user32.dll")] static extern bool GetKeyboardState(byte[] b); [DllImport("user32.dll")] static extern bool SetKeyboardState(byte[] b);
 public static void Key(string d,IntPtr w,int vk,int scan){Run(d,delegate(){Post(w,0x100,vk,1|(scan<<16));Thread.Sleep(70);Post(w,0x101,vk,unchecked((int)0xc0000001)|(scan<<16));});}'
Add-Type -TypeDefinition $src; Add-Type -Path "$aw\Desktop.cs"
if($a -eq 'new'){
  if(Get-Process upc,UbisoftConnect,UplayWebCore,Anno1800,Anno1800_plus -EA Ignore){throw 'Connect oder Anno laeuft schon'}
  [IO.File]::WriteAllText("$o\desk.txt",'AnnoDraftLab'+[guid]::NewGuid().ToString('N'))
}
$desk=[IO.File]::ReadAllText("$o\desk.txt")
$d=[InGameTestDesktopHost]::CreateDesktopW($desk,0,0,0,0x1ff,0)
if($d -eq 0 -or [InGameTestDesktopHost]::ObjectName($d) -ne $desk -or [InGameTestDesktopHost]::InputDesktop() -eq $desk){throw 'Desktop'}
if($a -in 'new','connect'){ [void][InGameTestDesktopHost]::Start("$launcher\UbisoftConnect.exe",'',$launcher,$desk); Start-Sleep $wait }
if($a -eq 'game'){ if(Get-Process Anno1800 -EA Ignore){throw 'Anno laeuft'}; [void][InGameTestDesktopHost]::Start("$bin\Anno1800.exe",'',$bin,$desk); Start-Sleep $wait }
$all=[InGameTestDesktopHost]::Windows($d) | %{ $p=Get-Process -Id $_.Pid -EA Ignore; [pscustomobject]@{H=[IntPtr]$_.Handle;Id=$_.Pid;Name=$p.Name;Path=$p.Path;Title=$_.Title;Info=$(try{[ScenarioTestWindow]::Info($desk,[IntPtr]$_.Handle)}catch{""})} }
if($a -in 'new','connect','game','windows'){ $all | ?{$_.Title -or $_.Info -match 'Chrome_WidgetWin'} | select H,Id,Name,Title,Info | ft -auto | Out-String -Width 160
  Get-Process upc,UbisoftConnect,Anno1800 -EA Ignore | %{ "$($_.Name) $($_.Id) auf Arbeitsdesktop: $([InGameTestDesktopHost]::HasInputWindow($_.Id))" }; return }
$sel=if($t -eq 'game'){@($all|?{$_.Path -eq "$bin\Anno1800.exe" -and $_.Title -eq 'Anno 1800'})}else{@($all|?{$_.Name -eq 'upc' -and $_.Title -eq 'Ubisoft Connect' -and $_.Info -match '^Chrome_WidgetWin_1'})}
if($sel.Count -ne 1){throw "Fenster nicht eindeutig: $($sel.Count)"}
$w=$sel[0].H; if([InGameTestDesktopHost]::HasInputWindow($sel[0].Id)){throw 'Fenster auf dem Arbeitsdesktop'}
[ScenarioTestWindow]::Dpi = $t -ne 'game' -or $env:TABDPI
switch($a){ 'sclick'{[ScenarioTestWindow]::SClick($desk,$w,$x,$y)} 'alt'{[ScenarioTestWindow]::AltKey($desk,$w,$x,$y)} 'click'{[ScenarioTestWindow]::Click($desk,$w,$x,$y)} 'rclick'{[ScenarioTestWindow]::RClick($desk,$w,$x,$y)} 'drag'{[ScenarioTestWindow]::Drag($desk,$w,$x,$y,$x2,$y2)} 'up'{[ScenarioTestWindow]::Up($desk,$w,$x,$y)} 'move'{[ScenarioTestWindow]::Move($desk,$w,$x,$y)} 'esc'{[ScenarioTestWindow]::Escape($desk,$w)} 'key'{[ScenarioTestWindow]::Key($desk,$w,$x,$y)} 'close'{[ScenarioTestWindow]::CloseGame($desk,$w)} 'wheel'{[ScenarioTestWindow]::Wheel($desk,$w,$x,$y,$x2)} 'size'{[ScenarioTestWindow]::Size($desk,$w,$x,$y)} 'show'{[ScenarioTestWindow]::Show($desk,$w,5)} }
Start-Sleep $wait; if($a -eq 'close'){return}
[ScenarioTestWindow]::Capture($desk,$w,"$o\H.bmp")
Add-Type -AssemblyName System.Drawing; $b=[Drawing.Image]::FromFile("$o\H.bmp"); "$($b.Width)x$($b.Height)"
if(!$n){$n=if($t -eq 'game'){'H'}else{'U'}}
if($b.Width -gt 2000 -and !$full){$s=[Drawing.Bitmap]::new($b,[int]($b.Width/2),[int]($b.Height/2));$s.Save("$o\$n.jpg",[Drawing.Imaging.ImageFormat]::Jpeg);$s.Dispose()}else{$b.Save("$o\$n.jpg",[Drawing.Imaging.ImageFormat]::Jpeg)}
$b.Dispose(); Remove-Item "$o\H.bmp"
