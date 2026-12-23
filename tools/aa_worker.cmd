@echo off
setlocal
set "PF=%~1"
if not defined PF exit /b 2
rem Derive the WSL path from the current directory so no machine-specific path is baked in.
set "UNIX=/mnt/%CD:~0,1%/%CD:~3%"
set "UNIX=%UNIX:\=/%"
"%SystemRoot%\System32\wsl.exe" -d Ubuntu -u root -- bash "%UNIX%\tools\aa_worker.sh" "%CD%" "%PF%"
if not exist "%CD%\IMPLEMENTED" exit /b 4
exit /b 0