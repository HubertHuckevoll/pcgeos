@echo off
set ENSUPD=
if not exist FREEGEOS\VAR(updatetag)\GSETUP.EXE goto FAILED
if exist UPDATE.BAT goto UPDATE
FREEGEOS\VAR(updatetag)\GSETUP.EXE /START
if errorlevel 1 goto FAILED
goto CHECK

:UPDATE
set ENSUPD=1
if not "%ENSUPD%"=="1" goto FAILED
call UPDATE.BAT
if not "%ENSUPD%"=="2" goto FAILED

:CHECK
if not exist GFS.INI goto FAILED
if not exist EC-dos(loader.exe) goto FAILED
if not "%ENSUPD%"=="2" goto LOAD
set ENSUPD=
del UPDATE.BAT
if exist UPDATE.BAT goto FAILED

:LOAD
if "%ENSSWAT%"=="1" goto END
EC-dos(loader.exe) %1 %2 %3 %4 %5 %6 %7 %8 %9
goto END

:FAILED
set ENSUPD=
echo Ensemble setup failed. Correct the problem and start Ensemble again.
:END
