@echo off
rem Enregistre le gestionnaire de vignettes FITS.
rem   register.bat           -> pour l'utilisateur courant (sans droits admin)
rem   register.bat machine   -> pour tous les utilisateurs (lancer en administrateur)
rem La DLL est enregistree a son emplacement actuel : ne pas la deplacer ensuite.
setlocal
set "DLL=%~dp0fitslens.dll"
if not exist "%DLL%" (
    echo fitslens.dll introuvable a cote de ce script.
    exit /b 1
)
if /i "%~1"=="machine" (
    regsvr32 /s "%DLL%"
) else (
    regsvr32 /s /n /i:user "%DLL%"
)
if errorlevel 1 (
    echo Echec de l'enregistrement. Pour "machine", lancez ce script en administrateur.
    exit /b 1
)
echo Vignettes FITS activees. Lancez rebuild_cache.bat si d'anciennes icones restent affichees.
