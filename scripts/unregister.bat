@echo off
rem Desenregistre le gestionnaire de vignettes FITS.
rem   unregister.bat           -> installation utilisateur courant
rem   unregister.bat machine   -> installation tous utilisateurs (lancer en administrateur)
setlocal
set "DLL=%~dp0fitslens.dll"
if /i "%~1"=="machine" (
    regsvr32 /s /u "%DLL%"
) else (
    regsvr32 /s /u /n /i:user "%DLL%"
)
if errorlevel 1 (
    echo Echec du desenregistrement.
    exit /b 1
)
echo Vignettes FITS desactivees.
