@echo off
rem Depuis Windows : teste et fabrique Animone 3D dans Ubuntu (WSL), sans GitHub.
rem   tools\fabriquer.bat installer   installe les outils (une fois ; tools/installer_outils.sh)
rem   tools\fabriquer.bat publier     les tests, tout fabriquer, puis la Release GitHub (il faut avoir commité et envoyé main)
rem   tools\fabriquer.bat publier sans-tests     pareil, sans jouer les tests
rem   tools\fabriquer.bat tests|nro|apk|nas|sanstests|tout   (tools/fabriquer.sh ; résultat dans dist\v0.1.<n>\)
setlocal
set DISTRO=Ubuntu-24.04
cd /d "%~dp0.."
for /f "delims=" %%i in ('wsl -d %DISTRO% -u root wslpath -a "%CD%"') do set ICI=%%i
if /i "%1"=="publier" goto publier
if /i "%1"=="installer" (
  rem Ubuntu dans WSL, si elle n'y est pas encore (on n'y travaille qu'en root : pas de compte à créer)
  wsl -d %DISTRO% -u root -- true >nul 2>&1 || wsl --install -d %DISTRO% --no-launch
  wsl -d %DISTRO% -u root -- true >nul 2>&1 || ubuntu2404.exe install --root
  for /f "delims=" %%i in ('wsl -d %DISTRO% -u root wslpath -a "%CD%"') do set ICI=%%i
)
if /i "%1"=="installer" (
  wsl -d %DISTRO% -u root -- bash -lc "cd '%ICI%' && sed 's/\r$//' tools/installer_outils.sh > /tmp/installer_outils.sh && bash /tmp/installer_outils.sh"
) else (
  wsl -d %DISTRO% -u root -- bash -lc "cd '%ICI%' && sed 's/\r$//' tools/fabriquer.sh > /tmp/fabriquer.sh && ANIMONE3D_DEPOT='%ICI%' bash /tmp/fabriquer.sh %*"
)
exit /b %errorlevel%

:publier
rem La Release doit correspondre au code de GitHub : rien en attente, et main envoyé
set RESTE=
for /f "delims=" %%i in ('git status --porcelain') do set RESTE=1
if defined RESTE echo Des fichiers ne sont pas commites : rien n'est publie. & exit /b 1
git fetch -q --tags origin main || exit /b 1
for /f %%i in ('git rev-parse HEAD') do set ICI_V=%%i
for /f %%i in ('git rev-parse origin/main') do set LA_V=%%i
if not "%ICI_V%"=="%LA_V%" echo main n'est pas le meme ici et sur GitHub : git push d'abord. & exit /b 1
set CIBLE=tout
if /i "%2"=="sans-tests" set CIBLE=sanstests
call "%~f0" %CIBLE% || exit /b 1
set /p N=<dist\numero.txt
set D=dist\v0.1.%N%
gh release create v0.1.%N% "%D%\animone3d.nro" "%D%\animone3d.elf" "%D%\animone3d.apk" "%D%\animone3d-nas.zip" --target %ICI_V% --title "Animone 3D v0.1.%N%" --notes-file tools\notes_release.md
exit /b %errorlevel%
