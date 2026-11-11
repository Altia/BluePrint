@ECHO OFF
SETLOCAL
REM ---------------------------------------------------------------------------
REM Play the agl-cluster design on Windows with the feeder driving it from the
REM feeder's simulated 43-second drive cycle.
REM
REM   run.bat [port]
REM
REM   port  blueprint's API port (default 7569)
REM
REM Needs the BluePrint server and client API in .altia\, which the Altia
REM BluePrint extension for VS Code writes when you run Setup AI and Tools...
REM in this folder, and the Visual Studio C++ tools to build the feeder.
REM
REM blueprint opens the design in its own window; the feeder runs here. Ctrl+C
REM (or closing the blueprint window) ends both. blueprint's output goes to
REM logs\blueprint.log and logs\blueprint.err.log.
REM ---------------------------------------------------------------------------

SET "PORT=%~1"
IF "%PORT%"=="" SET "PORT=7569"

SET "HERE=%~dp0"
SET "BLUEPRINT=%HERE%.altia\tools\blueprint\blueprint.exe"
SET "FEEDER=%HERE%feeder\build\agl-cluster-feeder.exe"
SET "LOGS=%HERE%logs"

IF NOT EXIST "%BLUEPRINT%" (
    ECHO run: no %BLUEPRINT% 1>&2
    ECHO run: open this folder in VS Code and run Setup AI and Tools... from the Altia BluePrint menu 1>&2
    EXIT /B 1
)

CALL "%HERE%feeder\build.bat" < NUL
IF ERRORLEVEL 1 EXIT /B %ERRORLEVEL%

IF NOT EXIST "%LOGS%" MKDIR "%LOGS%"

REM feeder\run-play.ps1 starts blueprint and the feeder and stops blueprint
REM when the feeder ends, even after Ctrl+C: a batch file cannot, since
REM answering Y to "Terminate batch job" skips everything after the feeder.
powershell.exe -NoProfile -ExecutionPolicy Bypass -File "%HERE%feeder\run-play.ps1" ^
    -Blueprint "%BLUEPRINT%" -Design "%HERE%main.abp" -Feeder "%FEEDER%" ^
    -Port %PORT% -Logs "%LOGS%"
EXIT /B %ERRORLEVEL%
