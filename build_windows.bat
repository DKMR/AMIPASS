@echo off
rem Build the native Windows GUI with the MSVC toolchain.
rem Run from a "Developer Command Prompt for VS" so cl.exe is on PATH.
rem (For MinGW instead, see the one-liner in README.md.)

setlocal
set SRC=decoder.c fwscan_common.c fwscan_win.c main_win32.c
set OUT=AMIPASS.exe

cl /nologo /O2 /W3 %SRC% ^
   /Fe:%OUT% ^
   /link /SUBSYSTEM:WINDOWS user32.lib gdi32.lib comdlg32.lib

if %ERRORLEVEL%==0 (
    echo.
    echo Built %OUT%
    echo Put UEFIExtract.exe next to %OUT% ^(or on your PATH^) before running.
) else (
    echo Build failed.
)
del *.obj 2>nul
endlocal
