@echo off
rem Start from the Ensemble root. Setup reports success through GEOSSETUP.
if not exist FREEGEOS\SETUP.BAT goto LOAD
set GEOSSETUP=
call FREEGEOS\SETUP.BAT
if not "%GEOSSETUP%"=="1" goto FAILED
if not exist GFS.INI goto FAILED
if not exist EC-dos(loader.exe) goto FAILED
set GEOSSETUP=
del FREEGEOS\SETUP.BAT
if exist FREEGEOS\SETUP.BAT goto FAILED

:LOAD
if "%1"=="/SETUP" goto END
EC-dos(loader.exe) %1 %2 %3 %4 %5 %6 %7 %8 %9
goto END

:FAILED
set GEOSSETUP=
echo Ensemble setup failed. Correct the problem and start Ensemble again.
:END
