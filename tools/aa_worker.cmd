@echo off
setlocal
set "PF=%~1"
if not defined PF exit /b 2
"%SystemRoot%\System32\wsl.exe" -d Ubuntu -u root -- bash /mnt/c/Users/eman5/slermes/tools/aa_worker.sh "%CD%" "%PF%"
if not exist "%CD%\IMPLEMENTED" exit /b 4
exit /b 0