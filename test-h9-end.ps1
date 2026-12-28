# From a Visual Studio x64 development prompt. Test sources contain stand-ins for
# USB, power control and registry writes. Only the actual session handler is copied.
$ErrorActionPreference='Stop'
Push-Location $PSScriptRoot
try {
New-Item -ItemType Directory -Path build -Force | Out-Null
$body=Get-Content -LiteralPath 'src\h9_idle.cpp' -Raw -Encoding utf8
$a=$body.IndexOf('namespace {' + [char]10 + '// All state except')
if($a -lt 0){$a=$body.IndexOf('// All state except');$a=$body.LastIndexOf('namespace {',$a)}
$b=$body.IndexOf('void resume(){',$a)
if ($a -le 0 -or $b -le $a){throw 'No session handler'}
$snippet=$body.Substring($a,$b-$a)
if($snippet -match 'HidD_|WriteFile|SendMessage|ExitWindows|InitiateSystemShutdown|CreateFileW|DeviceIoControl|OpenProcess'){throw 'Real I/O is not allowed'}
$path=(Join-Path (Get-Location) 'build\shutdown-handler.inc')
[IO.File]::WriteAllText($path,$snippet,[Text.UTF8Encoding]::new($false))
cl.exe /nologo /std:c++17 /permissive- /O2 /EHsc /utf-8 /W4 /MT /DNOMINMAX /D_UNICODE /DUNICODE /D_WIN32_WINNT=0x0A00 /DWINVER=0x0A00 /Ibuild tests\h9_shutdown_sim.cpp /Fo:build\h9_shutdown_sim.obj /Fe:build\h9_shutdown_sim.exe
if ($LASTEXITCODE){throw 'Compile failed'}
.\build\h9_shutdown_sim.exe
if ($LASTEXITCODE){throw 'Mock test failed'}

}finally{Pop-Location}
