@ECHO OFF
SETLOCAL
REM ---------------------------------------------------------------------------
REM Build agl-cluster-feeder for Windows against the Altia BluePrint C++ client
REM API. Windows has no KUKSA databroker, so this build has only the drive
REM simulator (--source sim); the AGL build (build.sh) adds the KUKSA client.
REM
REM   build.bat [client-dir]
REM
REM   client-dir  holds include\, lib\altia-blueprint-client.lib and VERSION.
REM               Default: .altia\client in the demo folder, which the Altia
REM               BluePrint extension for VS Code writes there when you run
REM               Setup AI and Tools...
REM
REM Needs the Visual Studio C++ tools (x64). The CRT follows the client's
REM VERSION (a Debug client links /MDd).
REM Output: build\agl-cluster-feeder.exe
REM ---------------------------------------------------------------------------

SET "HERE=%~dp0"
SET "PKG=%~f1"
IF "%~1"=="" SET "PKG=%HERE%..\.altia\client"
FOR %%I IN ("%PKG%") DO SET "PKG=%%~fI"

IF NOT EXIST "%PKG%\include\hmi\client.h" (
    ECHO build: no BluePrint client API at "%PKG%"
    ECHO build: open the demo folder in VS Code and run Setup AI and Tools... from the Altia BluePrint menu
    EXIT /B 1
)
IF NOT EXIST "%PKG%\lib\altia-blueprint-client.lib" (
    ECHO build: the client API at "%PKG%" has no lib\altia-blueprint-client.lib
    EXIT /B 1
)

SET "CRT=/MD"
FINDSTR /C:"configuration : Debug" "%PKG%\VERSION" >NUL 2>NUL && SET "CRT=/MDd"

REM A compiler, from the environment or from the newest Visual Studio
WHERE cl >NUL 2>NUL
IF NOT ERRORLEVEL 1 GOTO COMPILE

SET "VSWHERE=%ProgramFiles(x86)%\Microsoft Visual Studio\Installer\vswhere.exe"
SET "VSDIR="
IF EXIST "%VSWHERE%" (
    FOR /F "usebackq tokens=*" %%I IN (`"%VSWHERE%" -latest -products * -requires Microsoft.VisualStudio.Component.VC.Tools.x86.x64 -property installationPath`) DO SET "VSDIR=%%I"
)
IF "%VSDIR%"=="" (
    ECHO build: no cl.exe on PATH and no Visual Studio found; run from a developer prompt
    EXIT /B 1
)
CALL "%VSDIR%\VC\Auxiliary\Build\vcvars64.bat" >NUL

:COMPILE

SET "OUT=%HERE%build"
IF NOT EXIST "%OUT%" MKDIR "%OUT%"

ECHO build: %CRT% against "%PKG%"
cl /nologo /EHsc /std:c++17 /W3 /O2 %CRT% /Zi /D_CRT_SECURE_NO_WARNINGS ^
   /I"%PKG%\include" ^
   /Fo"%OUT%\\" /Fd"%OUT%\agl-cluster-feeder.pdb" /Fe"%OUT%\agl-cluster-feeder.exe" ^
   "%HERE%main.cpp" "%HERE%blueprint_link.cpp" "%HERE%vehicle_status.cpp" ^
   "%HERE%vss_provider.cpp" "%HERE%drive_simulator.cpp" ^
   /link "%PKG%\lib\altia-blueprint-client.lib" Ws2_32.lib
IF ERRORLEVEL 1 (
    ECHO build: FAILED
    EXIT /B 1
)

ECHO build: %OUT%\agl-cluster-feeder.exe
EXIT /B 0
