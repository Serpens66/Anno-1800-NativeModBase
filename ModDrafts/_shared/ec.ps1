# waits for the running host game and writes its exit code
$p=Get-Process Anno1800 -EA Stop | select -First 1; $h=$p.Handle; $p.WaitForExit(); "$(Get-Date -Format HH:mm:ss) pid $($p.Id) exit 0x$('{0:X8}' -f $p.ExitCode)"
