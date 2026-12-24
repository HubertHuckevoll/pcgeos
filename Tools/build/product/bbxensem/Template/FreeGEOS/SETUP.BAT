@echo off
rem This distribution owns this script. Call it from the Ensemble root.
rem ENSEMBLE.BAT removes it only after successful setup.
set GEOSSETUP=
if not exist ENSEMBLE.BAT goto FAILED
if not exist FREEGEOS\VAR(updatetag)\GSETUP.EXE goto FAILED
if exist GEOS.INI goto ACTIVATE
if exist GEOSEC.INI goto ACTIVATE
if exist GFS.INI goto NOINI
FREEGEOS\VAR(updatetag)\GSETUP.EXE
if errorlevel 1 goto FAILED
goto SUCCESS

:ACTIVATE
FREEGEOS\VAR(updatetag)\GSETUP.EXE ACTIVATE
if errorlevel 1 goto FAILED

:SUCCESS
set GEOSSETUP=1
goto END

:NOINI
echo ERROR: GFS.INI exists without GEOS.INI or GEOSEC.INI.
echo Restore the user INI before you retry setup.
goto END

:FAILED
echo ERROR: Cannot set up this distribution from the current directory.
:END
