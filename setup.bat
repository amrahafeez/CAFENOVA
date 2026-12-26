@echo off
rem Creates the CAFENOVA database with sample data. Run it once.
rem Another server name can be given:  setup.bat MYPC\NAME
setlocal
cd /d "%~dp0"
set "SERVER=%~1"
if "%SERVER%"=="" set "SERVER=localhost"

where sqlcmd >nul 2>nul
if errorlevel 1 set "PATH=%PATH%;C:\Program Files\Microsoft SQL Server\Client SDK\ODBC\170\Tools\Binn;C:\Program Files\Microsoft SQL Server\Client SDK\ODBC\180\Tools\Binn"

sqlcmd -S "%SERVER%" -E -C -b -h -1 -Q "SET NOCOUNT ON; IF DB_ID('CAFENOVA') IS NOT NULL RAISERROR('CAFENOVA already exists on this server.', 16, 1)"
if errorlevel 1 goto stopped
sqlcmd -S "%SERVER%" -E -C -b -I -i database.sql
if errorlevel 1 goto stopped
echo Done. The CAFENOVA database is ready.
if not defined NOPAUSE pause
exit /b 0

:stopped
echo Stopped. Read the message above.
if not defined NOPAUSE pause
exit /b 1
