@echo off
setlocal
set "PF=%~1"
if not defined PF exit /b 2
rem Resolve the WSL paths with wslpath so no drive/case is assumed.
for /f "usebackq delims=" %%P in (`wsl.exe -d Ubuntu -u root -- wslpath -u "%CD%" 2^>nul`) do set "UNIX=%%P"
for /f "usebackq delims=" %%P in (`wsl.exe -d Ubuntu -u root -- wslpath -u "%PF%" 2^>nul`) do set "PFU=%%P"
if not defined UNIX exit /b 3
if not defined PFU exit /b 3

"%SystemRoot%\System32\wsl.exe" -d Ubuntu -u root -- bash "%UNIX%/tools/aa_worker.sh" "%UNIX%" "%PFU%"
if not exist "%CD%\IMPLEMENTED" exit /b 4
exit /b 0