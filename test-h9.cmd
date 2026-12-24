@echo off
setlocal
cd /d "%~dp0"
if not exist build mkdir build
set "OPTS=/nologo /std:c++17 /O2 /EHsc /utf-8 /W4 /MT /DNOMINMAX /D_CRT_SECURE_NO_WARNINGS /D_UNICODE /DUNICODE /D_WIN32_WINNT=0x0A00 /DWINVER=0x0A00"
cl.exe %OPTS% tests\headset_settings_test.cpp /Fo:build\headset_settings_test.obj /Fe:build\headset_settings_test.exe || exit /b 1
build\headset_settings_test.exe || exit /b 1
cl.exe %OPTS% tests\h9_manual_test.cpp /Fo:build\h9_manual_test.obj /Fe:build\h9_manual_test.exe || exit /b 1
build\h9_manual_test.exe || exit /b 1
cl.exe %OPTS% tests\h9_idle_test.cpp /Fo:build\h9_idle_test.obj /Fe:build\h9_idle_test.exe /link user32.lib || exit /b 1
if /I "%~1"=="minute" (
    build\h9_idle_test.exe minute
) else (
    build\h9_idle_test.exe
)
exit /b %ERRORLEVEL%
