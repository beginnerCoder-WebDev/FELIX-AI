@echo off
rem Short command for the AI program: "felix --help" runs felix\build\felix_agent.exe --help.
rem Run setup-shortcuts.ps1 (in the FELIX-AI folder) once, and "felix" works in every new window.
setlocal
set "FELIX_EXE=%~dp0..\felix\build\felix_agent.exe"
if not exist "%FELIX_EXE%" set "FELIX_EXE=%~dp0..\felix\build_win\felix_agent.exe"
if not exist "%FELIX_EXE%" set "FELIX_EXE=%~dp0..\felix\build\Release\felix_agent.exe"
if not exist "%FELIX_EXE%" goto notbuilt
"%FELIX_EXE%" %*
exit /b %ERRORLEVEL%

:notbuilt
echo felix_agent.exe is not built yet. Build it once, in the felix folder: 1>&2
echo   cmake -S . -B build -G "MinGW Makefiles" 1>&2
echo   cmake --build build 1>&2
exit /b 1
