@echo off
rem Vide le cache des vignettes de l'Explorateur et le redemarre.
rem Les dllhost.exe (processus isoles qui chargent la DLL) sont aussi arretes,
rem ce qui libere fitslens.dll pour une recompilation.
taskkill /f /im explorer.exe >nul 2>&1
taskkill /f /im dllhost.exe >nul 2>&1
del /f /q "%LocalAppData%\Microsoft\Windows\Explorer\thumbcache_*.db" >nul 2>&1
start "" explorer.exe
echo Cache des vignettes vide.
