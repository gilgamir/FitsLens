@echo off
rem Compile la DLL (Release x64) puis l'installeur dist\FitsLens-Setup-<version>.exe
rem Pour une nouvelle version : modifier project(VERSION ...) dans CMakeLists.txt.
setlocal
cd /d "%~dp0"

set "CMAKE=cmake"
where cmake >nul 2>&1 || set "CMAKE=%ProgramFiles%\Microsoft Visual Studio\2022\Community\Common7\IDE\CommonExtensions\Microsoft\CMake\CMake\bin\cmake.exe"

set "ISCC=%LocalAppData%\Programs\Inno Setup 6\ISCC.exe"
if not exist "%ISCC%" set "ISCC=%ProgramFiles(x86)%\Inno Setup 6\ISCC.exe"
if not exist "%ISCC%" (
    echo Inno Setup 6 introuvable. Installez-le : winget install JRSoftware.InnoSetup
    exit /b 1
)

"%CMAKE%" -S . -B build -G "Visual Studio 17 2022" -A x64 || exit /b 1
"%CMAKE%" --build build --config Release || exit /b 1
"%ISCC%" /Q installer\fitslens.iss || exit /b 1
echo.
dir /b dist\*.exe
