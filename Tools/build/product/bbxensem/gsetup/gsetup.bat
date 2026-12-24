@echo off
rem GSETUP.BAT
rem GSETUP.EXE passes the distribution, drive, result file and user mode.
rem Default installs missing user files, or activates if GFS.INI is missing.
rem ACTIVATE preserves user files. INSTALL requires confirmation.
rem Only SUCCESS reports completion to the parent program.

if "%1"=="" goto NOENTRY
if "%3"=="" goto NOENTRY
set GI=
set GM=
set GS=

if not "%5"=="" goto USAGE
if not exist %1\gact.bat goto BADDIR
if "%4"=="activate" goto ACTIVATE
if "%4"=="ACTIVATE" goto ACTIVATE
if not exist %1\ginst.bat goto BADDIR
if "%4"=="install" goto CONFIRM
if "%4"=="INSTALL" goto CONFIRM
if not "%4"=="" goto USAGE

if exist geosec.ini goto CHECKINI
if exist geos.ini goto CHECKINI
if exist gfs.ini goto NOINI
goto INSTALL

:CHECKINI
if not exist gfs.ini goto ACTIVATE
echo Startup check complete.
goto SUCCESS

:CONFIRM
echo WARNING: Install will overwrite existing files in the current directory.
echo Press CTRL+C to cancel, or press any key to continue.
pause

:INSTALL
set GI=1
if not "%GI%"=="1" goto ENVFAIL

:ACTIVATE
if "%2"=="-" goto MAPFAIL
if "%2"=="" goto NOENTRY
if not exist %1\gsetup.exe goto BADDIR

rem Reserve these small variables before creating a mapping.
set GS=0
set GM=E
if not "%GS%"=="0" goto ENVFAIL
if not "%GM%"=="E" goto ENVFAIL

rem A file check cannot detect an empty drive or a drive without media.
%1\gsetup.exe /CHECKDRIVE %2
if errorlevel 1 goto BUSY
%1\gsetup.exe /QUIET emudrv %2 %1\
goto VERIFY

:TRYSUB
set GM=S
if not "%GM%"=="S" goto ENVFAIL
%1\gsetup.exe /QUIET subst %2 %1\
goto VERIFY

:TRYSW
set GM=W
if not "%GM%"=="W" goto ENVFAIL
%1\gsetup.exe /QUIET swsubst %2 %1\

rem Test real source files. Mapper exit codes differ between DOS versions.
:VERIFY
if not exist %2\gact.bat goto BADMAP
if not exist %2\gsetup.exe goto BADMAP
if not "%GI%"=="1" goto MAPPED
if not exist %2\ginst.bat goto BADMAP

:MAPPED
set GS=2
if not "%GS%"=="2" goto BADMAP
if not "%GI%"=="1" goto COPYACT

echo Installing from %1\setup\install to current target directory ...
call %2\ginst.bat %2
if not "%GS%"=="1" goto UNMAP
set GS=2

:COPYACT
echo Activating from %1\setup\activate to current target directory ...
call %2\gact.bat %2 %1
goto UNMAP

rem Remove a failed mapping before trying another command.
:BADMAP
%1\gsetup.exe /CHECKDRIVE %2
if errorlevel 2 goto CLEANERR
if not errorlevel 1 goto NEXTMAP

:UNMAP
if "%GM%"=="E" emudrv -d %2
if "%GM%"=="S" subst %2 /D
if "%GM%"=="W" swsubst %2 /D
%1\gsetup.exe /CHECKDRIVE %2
if errorlevel 1 goto CLEANERR

:NEXTMAP
if "%GS%"=="2" goto COPYFAIL
if "%GS%"=="1" goto FINISH
if "%GM%"=="E" goto TRYSUB
if "%GM%"=="S" goto TRYSW
goto MAPFAIL

:FINISH
echo.
if not exist gfs.ini goto COPYFAIL
if "%GI%"=="1" goto INSTDONE

echo Activate complete.
goto SUCCESS

:INSTDONE
echo Install complete.

:SUCCESS
echo OK>%3
goto END

:COPYFAIL
echo ERROR: Cannot copy setup files or generate GFS.INI.
goto END

:BUSY
echo ERROR: Setup drive %2 is occupied or cannot be checked.
goto END

:MAPFAIL
echo ERROR: Cannot map a free setup drive. Check EMUDRV, SUBST or SWSUBST.
echo ERROR: DOS must have a free drive letter within its LASTDRIVE limit.
goto END

:CLEANERR
echo ERROR: Cannot confirm removal of setup drive %2. Setup stopped.
goto END

:ENVFAIL
echo ERROR: Not enough DOS environment space for setup.
goto END

:NOENTRY
echo Use GSETUP.EXE from the Ensemble root directory.
goto END

:NOINI
echo ERROR: Restore GEOS.INI or GEOSEC.INI before installation.
goto END

:BADDIR
echo ERROR: Missing setup files.
goto END

:USAGE
echo NOTICE: Invalid arguments.
echo Usage: FREEGEOS\tag\GSETUP [INSTALL or ACTIVATE]

:END
set GI=
set GM=
set GS=
