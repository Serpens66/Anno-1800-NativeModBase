param($root,$mh)
$x="$root\Native\Documentation\out\enum-order"
$env:MINHOOK=$mh; $env:FFI="$x\allocation-validation\build\_deps\libffi-build\include"; $env:FFIX86="$x\ffi\libffi-3.4.8\src\x86"; $env:FFILIB="$x\allocation-validation\build\Release\nmb_ffi.lib"
& "$PSScriptRoot\host_test.cmd" "$PSScriptRoot\..\out\ht"
