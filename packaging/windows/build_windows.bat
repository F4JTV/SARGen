@echo off
rem ---------------------------------------------------------------------------
rem Builds SARGen for Windows x64 and packages it (installer + portable zip).
rem
rem Run from "x64 Native Tools Command Prompt for VS 2022".
rem
rem Environment (override before calling, or edit the defaults below):
rem   QTDIR       Qt for MSVC 64-bit, e.g. C:\Qt\6.8.3\msvc2022_64
rem   HACKRF_DIR  folder holding hackrf.dll, libusb-1.0.dll and pthreadVC*.dll
rem               (e.g. radioconda\Library\bin, or an SDR++ Windows build)
rem   ISCC        Inno Setup compiler (ISCC.exe)
rem ---------------------------------------------------------------------------
setlocal EnableExtensions EnableDelayedExpansion

set "ROOT=%~dp0..\.."
for %%I in ("%ROOT%") do set "ROOT=%%~fI"
set "BUILD=%ROOT%\build-windows"
set "DIST=%ROOT%\dist"
set "STAGE=%DIST%\SARGen"

if "%QTDIR%"=="" set "QTDIR=C:\Qt\6.8.3\msvc2022_64"
if "%HACKRF_DIR%"=="" set "HACKRF_DIR=%ROOT%\third_party\hackrf\bin"
if "%ISCC%"=="" set "ISCC=C:\Program Files (x86)\Inno Setup 6\ISCC.exe"

if not exist "%QTDIR%\bin\windeployqt.exe" (
    echo [ERROR] Qt not found in "%QTDIR%". Set QTDIR to your msvc2022_64 Qt folder.
    exit /b 1
)
where cl >nul 2>nul
if errorlevel 1 (
    echo [ERROR] MSVC not found. Open the "x64 Native Tools Command Prompt for VS 2022".
    exit /b 1
)

rem Version from CMakeLists.txt (first "VERSION x.y.z" line = project version)
set "VERSION="
for /f "tokens=2" %%V in ('findstr /r /c:"^ *VERSION [0-9]" "%ROOT%\CMakeLists.txt"') do (
    if not defined VERSION set "VERSION=%%V"
)
echo SARGen %VERSION% - Qt: %QTDIR%

set "GENERATOR=Ninja"
where ninja >nul 2>nul
if errorlevel 1 set "GENERATOR=NMake Makefiles"

cmake -S "%ROOT%" -B "%BUILD%" -G "%GENERATOR%" -DCMAKE_BUILD_TYPE=Release -DCMAKE_PREFIX_PATH="%QTDIR%"
if errorlevel 1 exit /b 1
cmake --build "%BUILD%" --config Release
if errorlevel 1 exit /b 1

rem ---- Stage the application ----
if exist "%STAGE%" rmdir /s /q "%STAGE%"
mkdir "%STAGE%"
copy /y "%BUILD%\sargen.exe" "%STAGE%\" >nul
"%QTDIR%\bin\windeployqt.exe" --release --no-translations --compiler-runtime ^
    --qmldir "%ROOT%\qml" "%STAGE%\sargen.exe"
if errorlevel 1 exit /b 1

rem ---- HackRF runtime (loaded at run time by SARGen) ----
if exist "%HACKRF_DIR%\hackrf.dll" (
    copy /y "%HACKRF_DIR%\hackrf.dll" "%STAGE%\" >nul
    if exist "%HACKRF_DIR%\libusb-1.0.dll" copy /y "%HACKRF_DIR%\libusb-1.0.dll" "%STAGE%\" >nul
    for %%P in ("%HACKRF_DIR%\pthreadVC*.dll") do copy /y "%%~fP" "%STAGE%\" >nul
    echo HackRF libraries copied from %HACKRF_DIR%
) else (
    echo [WARNING] hackrf.dll not found in "%HACKRF_DIR%".
    echo           SARGen will start, but transmission stays disabled until
    echo           hackrf.dll ^(+ libusb-1.0.dll, pthreadVC*.dll^) is placed next to sargen.exe.
)

copy /y "%ROOT%\LICENSE" "%STAGE%\LICENSE.txt" >nul
copy /y "%ROOT%\README.md" "%STAGE%\README.md" >nul

rem ---- Portable zip ----
set "ZIP=%DIST%\SARGen-%VERSION%-windows-x64-portable.zip"
if exist "%ZIP%" del /q "%ZIP%"
powershell -NoProfile -Command "Compress-Archive -Path '%STAGE%' -DestinationPath '%ZIP%'"
echo Portable: %ZIP%

rem ---- Installer ----
if exist "%ISCC%" (
    "%ISCC%" /Q "/DMyAppVersion=%VERSION%" "/DSourceDir=%STAGE%" "/DOutputDir=%DIST%" ^
        "%ROOT%\packaging\windows\sargen.iss"
    if errorlevel 1 exit /b 1
    echo Installer: %DIST%\SARGen-%VERSION%-setup.exe
) else (
    echo [WARNING] Inno Setup not found at "%ISCC%": installer skipped.
)

echo.
echo Done.
endlocal
