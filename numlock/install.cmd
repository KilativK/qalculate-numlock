@echo off
rem Installs this calculator for the current user and removes the old AutoHotkey script.
powershell -NoProfile -Command "Get-CimInstance Win32_Process -Filter \"Name like 'AutoHotkey%%'\" | Where-Object CommandLine -like '*NumLockCalc.ahk*' | ForEach-Object { Stop-Process -Id $_.ProcessId }"
del "%APPDATA%\Microsoft\Windows\Start Menu\Programs\Startup\NumLockCalc.ahk" 2>nul
taskkill /F /IM qalculate-qt.exe >nul 2>&1
timeout /t 3 /nobreak >nul
set "TARGET=%LOCALAPPDATA%\Programs\QalculateNumLock"
robocopy "%~dp0." "%TARGET%" /E /R:2 /W:2 /NFL /NDL /NJH /NJS >nul
if errorlevel 8 (echo Copy failed. & pause & exit /b 1)
rem Clear the "downloaded from the internet" mark on the installed files only, so Windows does not ask at every start.
powershell -NoProfile -Command "Get-ChildItem -LiteralPath $env:TARGET -Recurse -File | Unblock-File"
start "" "%TARGET%\bin\qalculate-qt.exe"
rem Start menu shortcut.
powershell -NoProfile -Command "$s = (New-Object -ComObject WScript.Shell).CreateShortcut([Environment]::GetFolderPath('Programs') + '\Qalculate NumLock.lnk'); $s.TargetPath = $env:TARGET + '\bin\qalculate-qt.exe'; $s.WorkingDirectory = $env:TARGET + '\bin'; $s.Save()"
