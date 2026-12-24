@echo off
rem Run in an x64 Native Tools prompt. Optional argument: upstream v1.1.5 source root.
setlocal
set "ORIG=%~f1"
cd /d "%~dp0"
if not exist build\text mkdir build\text
cd build\text || exit /b 1
if not defined ORIG goto CURRENT
if not exist "%ORIG%\src\krispy_ui.cpp" exit /b 2
call :COMPILE "%ORIG%\src" original || exit /b 3
original.exe original || exit /b 4
:CURRENT
call :COMPILE "%~dp0src" community || exit /b 5
if defined ORIG goto COMPARE
community.exe || exit /b 6
exit /b 0
:COMPARE
community.exe compare || exit /b 6
fc /b old-layout.txt new-layout.txt >nul || exit /b 7
echo PASS matching layout and text metrics. Image in build\text\BatteryHub-comparison.png
exit /b 0
:COMPILE
cl.exe /nologo /std:c++17 /EHsc /utf-8 /O2 /MT /Gy /DNOMINMAX /DUNICODE /D_UNICODE ^
 /I"%~1" "%~dp0tests\text_test.cpp" "%~1\strip_view.cpp" "%~1\krispy_ui.cpp" "%~1\pixel_gear.cpp" ^
 /Fe:%~2.exe /link /OPT:REF Gdi32.lib User32.lib Advapi32.lib Gdiplus.lib Msimg32.lib
exit /b %ERRORLEVEL%
